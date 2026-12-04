#ifndef WALNUT_SORT_HPP
#define WALNUT_SORT_HPP

#include "walnut_runtime.hpp"
#include "walnut_order.hpp"
#include "fizmo/../../Source/Arrays/common/algorithms/sort_adaptive.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <numeric>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__GNUC__) || defined(__clang__)
#define WALNUT_SORT_OUTLINE __attribute__((noinline))
#else
#define WALNUT_SORT_OUTLINE
#endif

namespace walnut_rt {
namespace sorting {

template <typename... T>
struct ttag {};

namespace detail {

namespace algo = fizmo::arrays::algo;

enum key_class : std::uint8_t {
    class_neg_inf       = 0,
    class_negative      = 1,
    class_positive      = 2,
    class_pos_inf       = 3,
    class_nan           = 4,
    class_undefined     = 5,
    class_indeterminate = 6
};

template <typename T>
struct order_less {
    bool descending = false;
    bool operator()(const T& a, const T& b) const { return descending ? total_greater(a, b) : total_less(a, b); }
};

template <std::size_t B>
inline void put_magnitude(const mp::umag<B>& m, std::uint8_t* out, bool invert) noexcept {
    if constexpr (B <= 64) {
        constexpr std::size_t nb = B / 8;
        const std::uint64_t v = m.to_u64();
        for (std::size_t i = 0; i < nb; ++i) out[i] = static_cast<std::uint8_t>(v >> (8 * (nb - 1 - i)));
    } else {
        constexpr std::size_t words = B / 64;
        for (std::size_t w = 0; w < words; ++w) {
            const std::uint64_t v = (m >> (64 * (words - 1 - w))).to_u64();
            for (std::size_t i = 0; i < 8; ++i) out[w * 8 + i] = static_cast<std::uint8_t>(v >> (8 * (7 - i)));
        }
    }
    if (invert) {
        for (std::size_t i = 0; i < B / 8; ++i) out[i] = static_cast<std::uint8_t>(~out[i]);
    }
}

template <typename T, typename = void>
struct Key {
    static constexpr bool value = false;
};

template <typename T>
struct Key<T, std::enable_if_t<is_plain_int_v<T>>> {
    static constexpr bool        value     = true;
    static constexpr bool        has_class = false;
    static constexpr std::size_t bytes     = sizeof(T);

    static void write(const T& x, std::uint8_t* out) noexcept {
        using U = std::make_unsigned_t<T>;
        U u = static_cast<U>(x);
        if constexpr (std::is_signed_v<T>) u = static_cast<U>(u ^ (U(1) << (sizeof(T) * 8 - 1)));
        for (std::size_t i = 0; i < bytes; ++i) out[i] = static_cast<std::uint8_t>(static_cast<std::uint64_t>(u) >> (8 * (bytes - 1 - i)));
    }
};

template <typename T>
struct Key<T, std::enable_if_t<std::is_enum_v<T>>> {
    using U = std::underlying_type_t<T>;
    static constexpr bool        value     = true;
    static constexpr bool        has_class = false;
    static constexpr std::size_t bytes     = sizeof(U);

    static void write(const T& x, std::uint8_t* out) noexcept { Key<U>::write(static_cast<U>(x), out); }
};

template <>
struct Key<bool> {
    static constexpr bool        value     = true;
    static constexpr bool        has_class = false;
    static constexpr std::size_t bytes     = 1;

    static void write(const bool& x, std::uint8_t* out) noexcept { out[0] = x ? 1 : 0; }
};

template <typename T>
struct Key<T, std::enable_if_t<std::is_floating_point_v<T>>> {
    static constexpr bool        value     = true;
    static constexpr bool        has_class = true;
    static constexpr std::size_t bytes     = 1 + sizeof(T);

    static void write(const T& x, std::uint8_t* out) noexcept {
        std::memset(out, 0, bytes);
        if (std::isnan(x)) { out[0] = class_nan; return; }
        if (std::isinf(x)) { out[0] = x < 0 ? class_neg_inf : class_pos_inf; return; }
        if (x == T(0)) { out[0] = class_positive; return; }
        const bool negative = x < T(0);
        out[0] = negative ? class_negative : class_positive;
        const T mag = std::fabs(x);
        using U = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
        U u = 0;
        std::memcpy(&u, &mag, sizeof(T) < sizeof(U) ? sizeof(T) : sizeof(U));
        for (std::size_t i = 0; i < sizeof(U) && i + 1 < bytes; ++i) out[1 + i] = static_cast<std::uint8_t>(static_cast<std::uint64_t>(u) >> (8 * (sizeof(U) - 1 - i)));
        if (negative) {
            for (std::size_t i = 1; i < bytes; ++i) out[i] = static_cast<std::uint8_t>(~out[i]);
        }
    }
};

template <typename T>
struct Key<T, std::enable_if_t<is_wint<T>::value>> {
    static constexpr std::size_t bits      = wint_bits<T>::value;
    static constexpr bool        value     = true;
    static constexpr bool        has_class = true;
    static constexpr std::size_t bytes     = 1 + bits / 8;

    static void write(const T& x, std::uint8_t* out) noexcept {
        switch (x.kind()) {
            case special_kind::neg_inf:       std::memset(out, 0, bytes); out[0] = class_neg_inf; return;
            case special_kind::pos_inf:       std::memset(out, 0, bytes); out[0] = class_pos_inf; return;
            case special_kind::nan:           std::memset(out, 0, bytes); out[0] = class_nan; return;
            case special_kind::undefined:     std::memset(out, 0, bytes); out[0] = class_undefined; return;
            case special_kind::indeterminate: std::memset(out, 0, bytes); out[0] = class_indeterminate; return;
            default: break;
        }
        const bool negative = x.is_negative() && !x.is_zero();
        out[0] = negative ? class_negative : class_positive;
        put_magnitude<bits>(x.magnitude(), out + 1, negative);
    }
};

template <typename T>
struct Key<T, std::enable_if_t<is_signed_floatmp<T>::value>> {
    static constexpr std::size_t bits      = floatmp_bits<T>::value;
    static constexpr bool        value     = true;
    static constexpr bool        has_class = true;
    static constexpr std::size_t bytes     = 1 + bits / 8;

    static void write(const T& x, std::uint8_t* out) noexcept {
        std::memset(out, 0, bytes);
        if (x.is_nan()) { out[0] = class_nan; return; }
        if (x.is_undefined()) { out[0] = class_undefined; return; }
        if (x.is_indeterminate()) { out[0] = class_indeterminate; return; }
        if (x.is_infinite()) { out[0] = x.is_negative() ? class_neg_inf : class_pos_inf; return; }
        if (x.is_zero()) { out[0] = class_positive; return; }
        const bool negative = x.is_negative();
        out[0] = negative ? class_negative : class_positive;
        put_magnitude<bits>(x.get_bits().magnitude(), out + 1, negative);
    }
};

template <typename T>
struct Key<T, std::enable_if_t<is_unsigned_floatmp<T>::value>> {
    using Core = std::decay_t<decltype(std::declval<const T&>().as_signed_core())>;
    static constexpr bool        value     = true;
    static constexpr bool        has_class = true;
    static constexpr std::size_t bytes     = Key<Core>::bytes;

    static void write(const T& x, std::uint8_t* out) noexcept { Key<Core>::write(x.as_signed_core(), out); }
};

template <typename T>
inline constexpr bool has_key_v = Key<T>::value;

template <typename T>
inline constexpr bool is_string_v = std::is_same_v<T, std::string>;

template <std::size_t KB>
struct Record {
    std::array<std::uint8_t, KB> key;
    std::size_t                  index;
};

template <std::size_t KB, typename T>
struct ValueRecord {
    std::array<std::uint8_t, KB> key;
    T                            value;
};

template <std::size_t KB>
inline void make_descending(std::array<std::uint8_t, KB>& k, bool has_class) noexcept {
    if (!has_class) {
        for (std::uint8_t& b : k) b = static_cast<std::uint8_t>(~b);
        return;
    }
    if (k[0] > class_pos_inf) return;
    k[0] = static_cast<std::uint8_t>(class_pos_inf - k[0]);
    for (std::size_t i = 1; i < KB; ++i) k[i] = static_cast<std::uint8_t>(~k[i]);
}

template <std::size_t KB, typename R>
inline void lsd_records(std::vector<R>& r) {
    const std::size_t n = r.size();
    std::vector<std::array<std::size_t, 256>> counts(KB);
    for (auto& c : counts) c.fill(0);
    for (const R& rec : r) {
        for (std::size_t p = 0; p < KB; ++p) ++counts[p][rec.key[p]];
    }
    std::vector<R> tmp(n);
    for (std::size_t step = 0; step < KB; ++step) {
        const std::size_t p = KB - 1 - step;
        std::array<std::size_t, 256>& c = counts[p];
        if (c[r[0].key[p]] == n) continue;
        std::size_t sum = 0;
        for (std::size_t b = 0; b < 256; ++b) {
            const std::size_t t = c[b];
            c[b] = sum;
            sum += t;
        }
        for (R& rec : r) tmp[c[rec.key[p]]++] = std::move(rec);
        r.swap(tmp);
    }
}

template <std::size_t KB, typename R>
inline bool key_less_from(const R& a, const R& b, std::size_t d) noexcept {
    return std::memcmp(a.key.data() + d, b.key.data() + d, KB - d) < 0;
}

template <std::size_t KB, typename R>
inline void msd_records(R* a, R* buf, std::size_t n, std::size_t d) {
    while (true) {
        if (d >= KB) return;
        if (n < 32) {
            for (std::size_t i = 1; i < n; ++i) {
                if (!key_less_from<KB>(a[i], a[i - 1], d)) continue;
                R held = std::move(a[i]);
                std::size_t j = i;
                do {
                    a[j] = std::move(a[j - 1]);
                    --j;
                } while (j > 0 && key_less_from<KB>(held, a[j - 1], d));
                a[j] = std::move(held);
            }
            return;
        }
        std::array<std::size_t, 257> offsets{};
        for (std::size_t i = 0; i < n; ++i) ++offsets[static_cast<std::size_t>(a[i].key[d]) + 1];
        if (offsets[static_cast<std::size_t>(a[0].key[d]) + 1] == n) {
            ++d;
            continue;
        }
        for (std::size_t b = 0; b < 256; ++b) offsets[b + 1] += offsets[b];
        std::array<std::size_t, 256> pos{};
        for (std::size_t b = 0; b < 256; ++b) pos[b] = offsets[b];
        for (std::size_t i = 0; i < n; ++i) buf[pos[a[i].key[d]]++] = std::move(a[i]);
        std::move(buf, buf + n, a);
        for (std::size_t b = 0; b < 256; ++b) {
            const std::size_t len = offsets[b + 1] - offsets[b];
            if (len > 1) msd_records<KB>(a + offsets[b], buf, len, d + 1);
        }
        return;
    }
}

template <std::size_t KB, typename R>
inline void radix_records(std::vector<R>& r) {
    if constexpr (KB <= 1) {
        lsd_records<KB>(r);
    } else {
        std::vector<R> buf(r.size());
        msd_records<KB>(r.data(), buf.data(), r.size(), 0);
    }
}

template <typename K>
WALNUT_SORT_OUTLINE inline std::vector<std::size_t> radix_order(const K* keys, std::size_t n, bool descending) {
    constexpr std::size_t KB = Key<K>::bytes;
    std::vector<Record<KB>> r(n);
    for (std::size_t i = 0; i < n; ++i) {
        Key<K>::write(keys[i], r[i].key.data());
        if (descending) make_descending<KB>(r[i].key, Key<K>::has_class);
        r[i].index = i;
    }
    radix_records<KB>(r);
    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) order[i] = r[i].index;
    return order;
}

template <typename T>
WALNUT_SORT_OUTLINE inline void radix_values(T* a, std::size_t n, bool descending) {
    constexpr std::size_t KB = Key<T>::bytes;
    using R = ValueRecord<KB, T>;
    std::vector<R> r(n);
    for (std::size_t i = 0; i < n; ++i) {
        Key<T>::write(a[i], r[i].key.data());
        if (descending) make_descending<KB>(r[i].key, Key<T>::has_class);
        r[i].value = std::move(a[i]);
    }
    radix_records<KB>(r);
    for (std::size_t i = 0; i < n; ++i) a[i] = std::move(r[i].value);
}

inline int char_at(const std::string& s, std::size_t d) noexcept {
    return d < s.size() ? static_cast<int>(static_cast<unsigned char>(s[d])) + 1 : 0;
}

inline bool suffix_less(const std::string& a, const std::string& b, std::size_t d) noexcept {
    const std::size_t la = a.size() > d ? a.size() - d : 0;
    const std::size_t lb = b.size() > d ? b.size() - d : 0;
    const std::size_t m = la < lb ? la : lb;
    const int c = m ? std::memcmp(a.data() + d, b.data() + d, m) : 0;
    return c < 0 || (c == 0 && la < lb);
}

inline void multikey_quicksort(std::size_t* idx, std::size_t n, std::size_t d, const std::string* keys) {
    while (n > 1) {
        if (n < 16) {
            for (std::size_t i = 1; i < n; ++i) {
                const std::size_t held = idx[i];
                std::size_t j = i;
                while (j > 0 && suffix_less(keys[held], keys[idx[j - 1]], d)) {
                    idx[j] = idx[j - 1];
                    --j;
                }
                idx[j] = held;
            }
            return;
        }
        const int x = char_at(keys[idx[0]], d);
        const int y = char_at(keys[idx[n / 2]], d);
        const int z = char_at(keys[idx[n - 1]], d);
        const int pivot = std::max(std::min(x, y), std::min(std::max(x, y), z));
        std::size_t lt = 0;
        std::size_t i = 0;
        std::size_t gt = n;
        while (i < gt) {
            const int c = char_at(keys[idx[i]], d);
            if (c < pivot) std::swap(idx[lt++], idx[i++]);
            else if (c > pivot) std::swap(idx[i], idx[--gt]);
            else ++i;
        }
        multikey_quicksort(idx, lt, d, keys);
        multikey_quicksort(idx + gt, n - gt, d, keys);
        if (pivot == 0) return;
        idx += lt;
        n = gt - lt;
        ++d;
    }
}

WALNUT_SORT_OUTLINE inline std::vector<std::size_t> string_order(const std::string* keys, std::size_t n, bool descending) {
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t(0));
    multikey_quicksort(order.data(), n, 0, keys);
    if (descending) std::reverse(order.begin(), order.end());
    std::size_t start = 0;
    for (std::size_t i = 1; i <= n; ++i) {
        if (i == n || keys[order[i]] != keys[order[start]]) {
            if (i - start > 1) std::sort(order.begin() + static_cast<std::ptrdiff_t>(start), order.begin() + static_cast<std::ptrdiff_t>(i));
            start = i;
        }
    }
    return order;
}

template <typename K>
inline std::size_t radix_threshold() noexcept {
    constexpr std::size_t KB = Key<K>::bytes;
    if constexpr (KB <= 5) return 256;
    else if constexpr (KB <= 9) return 512;
    else return 1024;
}

template <typename K>
WALNUT_SORT_OUTLINE inline std::vector<std::size_t> stable_order(const K* keys, std::size_t n, bool descending) {
    if constexpr (is_string_v<K>) {
        if (n >= 32) return string_order(keys, n, descending);
    } else if constexpr (has_key_v<K>) {
        if (n >= radix_threshold<K>()) return radix_order(keys, n, descending);
    }
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t(0));
    const order_less<K> less{descending};
    auto by_key = [&](std::size_t i, std::size_t j) { return less(keys[i], keys[j]); };
    algo::stable_sort(order.data(), n, by_key);
    return order;
}

template <typename T>
WALNUT_SORT_OUTLINE inline void apply_order(T* a, const std::vector<std::size_t>& order) {
    const std::size_t n = order.size();
    std::vector<T> moved;
    moved.reserve(n);
    for (std::size_t i = 0; i < n; ++i) moved.push_back(std::move(a[order[i]]));
    for (std::size_t i = 0; i < n; ++i) a[i] = std::move(moved[i]);
}

inline void sort_bools(bool* a, std::size_t n, bool descending) noexcept {
    std::size_t trues = 0;
    for (std::size_t i = 0; i < n; ++i) trues += a[i] ? 1 : 0;
    const std::size_t falses = n - trues;
    for (std::size_t i = 0; i < n; ++i) a[i] = descending ? (i < trues) : (i >= falses);
}

template <typename T>
WALNUT_SORT_OUTLINE inline bool counting_plain(T* a, std::size_t n, bool descending, std::size_t limit) {
    using U = std::make_unsigned_t<T>;
    T lo = a[0];
    T hi = a[0];
    auto span_of = [&]() { return static_cast<std::uint64_t>(static_cast<U>(static_cast<U>(hi) - static_cast<U>(lo))); };
    for (std::size_t i = 1; i < n; ++i) {
        if (a[i] < lo) lo = a[i];
        else if (hi < a[i]) hi = a[i];
        else continue;
        if (span_of() >= limit) return false;
    }
    const std::uint64_t span = span_of();
    const std::size_t range = static_cast<std::size_t>(span) + 1;
    std::vector<std::size_t> counts(range, 0);
    for (std::size_t i = 0; i < n; ++i) ++counts[static_cast<std::size_t>(static_cast<U>(static_cast<U>(a[i]) - static_cast<U>(lo)))];
    std::size_t out = 0;
    for (std::size_t k = 0; k < range; ++k) {
        const std::size_t slot = descending ? range - 1 - k : k;
        const T v = static_cast<T>(static_cast<U>(static_cast<U>(lo) + static_cast<U>(slot)));
        for (std::size_t m = counts[slot]; m > 0; --m) a[out++] = v;
    }
    return true;
}

template <typename T>
WALNUT_SORT_OUTLINE inline bool counting_wint(T* a, std::size_t n, bool descending, std::size_t limit) {
    static_assert(wint_bits<T>::value <= 32, "counting_wint works on integers of 32 bits or fewer");
    std::array<std::size_t, 6> specials{};
    bool any_finite = false;
    long long lo = 0;
    long long hi = 0;
    auto value_of = [](const T& x) -> long long {
        const long long m = static_cast<long long>(x.magnitude().to_u64());
        return x.is_negative() ? -m : m;
    };
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint8_t c = coarse_class_of(a[i]);
        if (c != coarse_finite) {
            ++specials[c];
            continue;
        }
        const long long v = value_of(a[i]);
        if (!any_finite) {
            lo = hi = v;
            any_finite = true;
        } else if (v < lo || v > hi) {
            if (v < lo) lo = v;
            else hi = v;
            if (static_cast<std::uint64_t>(hi - lo) >= limit) return false;
        }
    }
    const std::uint64_t span = any_finite ? static_cast<std::uint64_t>(hi - lo) : 0;
    if (span >= limit) return false;
    const std::size_t range = any_finite ? static_cast<std::size_t>(span) + 1 : 0;
    std::vector<std::size_t> counts(range, 0);
    for (std::size_t i = 0; i < n; ++i) {
        if (coarse_class_of(a[i]) == coarse_finite) ++counts[static_cast<std::size_t>(value_of(a[i]) - lo)];
    }
    std::size_t out = 0;
    auto put = [&](const T& v, std::size_t times) {
        for (std::size_t m = 0; m < times; ++m) a[out++] = v;
    };
    auto put_finite = [&]() {
        for (std::size_t k = 0; k < range; ++k) {
            const std::size_t slot = descending ? range - 1 - k : k;
            if (counts[slot] == 0) continue;
            const long long v = lo + static_cast<long long>(slot);
            const std::uint64_t mag = static_cast<std::uint64_t>(v < 0 ? -v : v);
            put(T::from_magnitude(typename T::mag_type(mag), v < 0), counts[slot]);
        }
    };
    const T neg_inf = T::from_kind(special_kind::neg_inf);
    const T pos_inf = T::from_kind(special_kind::pos_inf);
    if (descending) {
        put(pos_inf, specials[coarse_pos_inf]);
        put_finite();
        put(neg_inf, specials[coarse_neg_inf]);
    } else {
        put(neg_inf, specials[coarse_neg_inf]);
        put_finite();
        put(pos_inf, specials[coarse_pos_inf]);
    }
    put(T::from_kind(special_kind::nan), specials[coarse_nan]);
    put(T::from_kind(special_kind::undefined), specials[coarse_undefined]);
    put(T::from_kind(special_kind::indeterminate), specials[coarse_indeterminate]);
    return true;
}

template <typename T>
inline std::size_t auto_counting_limit(std::size_t n) noexcept {
    return 2 * n + 256;
}

inline std::size_t explicit_counting_limit(std::size_t n) noexcept {
    return 4 * n + 1024;
}

template <typename T>
inline bool all_finite(const T* a, std::size_t n) {
    if constexpr (has_total_order_v<T>) {
        for (std::size_t i = 0; i < n; ++i) {
            if (coarse_class_of(a[i]) != coarse_finite) return false;
        }
    }
    return true;
}

template <typename T, typename C>
inline void run_comparison(T* a, std::size_t n, bool stable, C less) {
    if (n < 24 || stable) algo::stable_sort(a, n, less);
    else algo::pdq_sort(a, n, less);
}

template <typename T>
WALNUT_SORT_OUTLINE inline void comparison_sort(T* a, std::size_t n, bool descending, bool stable) {
    if (all_finite(a, n)) {
        if (descending) run_comparison(a, n, stable, [](const T& x, const T& y) { return static_cast<bool>(y < x); });
        else run_comparison(a, n, stable, [](const T& x, const T& y) { return static_cast<bool>(x < y); });
        return;
    }
    run_comparison(a, n, stable, order_less<T>{descending});
}

template <typename T>
WALNUT_SORT_OUTLINE inline void sort_hardware_floats(T* a, std::size_t n, bool descending) {
    std::size_t kept = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (!std::isnan(a[i])) a[kept++] = a[i];
    }
    if (kept > 1) algo::radix_sort_lsd(a, kept);
    if (descending) std::reverse(a, a + kept);
    for (std::size_t i = kept; i < n; ++i) a[i] = std::numeric_limits<T>::quiet_NaN();
}

template <typename T>
inline constexpr bool has_fast_key_v = is_plain_int_v<T> || std::is_enum_v<T> || std::is_same_v<T, bool> || std::is_floating_point_v<T>;

template <typename T>
inline constexpr bool parallel_safe_v = has_fast_key_v<T> || is_wint<T>::value || is_signed_floatmp<T>::value || is_unsigned_floatmp<T>::value || is_string_v<T>;

template <typename T, bool Descending>
struct pair_test {
    const T* a;

    bool operator()(std::size_t i) const noexcept {
        const T& x = a[i];
        const T& y = a[i + 1];
        if constexpr (std::is_same_v<T, bool>) {
            if constexpr (Descending) return !x & y;
            else return x & !y;
        } else if constexpr (std::is_enum_v<T>) {
            using U = std::underlying_type_t<T>;
            if constexpr (Descending) return static_cast<U>(x) < static_cast<U>(y);
            else return static_cast<U>(y) < static_cast<U>(x);
        } else if constexpr (is_plain_int_v<T>) {
            if constexpr (Descending) return x < y;
            else return y < x;
        } else {
            const bool xn = x != x;
            const bool yn = y != y;
            if constexpr (Descending) return (xn & !yn) | (!xn & !yn & (x < y));
            else return (xn & !yn) | (!xn & !yn & (y < x));
        }
    }
};

template <typename T, bool Descending>
struct total_pair_test {
    const T* a;

    bool operator()(std::size_t i) const {
        if constexpr (Descending) return total_greater(a[i + 1], a[i]);
        else return total_less(a[i + 1], a[i]);
    }
};

template <typename T, typename C>
struct comp_pair_test {
    const T* a;
    const C* comp;

    bool operator()(std::size_t i) const { return static_cast<bool>((*comp)(a[i + 1], a[i])); }
};

inline constexpr std::size_t scan_block = 256;
inline constexpr std::size_t head_pairs = 64;
inline constexpr std::size_t probe_count = 32;
inline constexpr std::size_t probe_min_pairs = 8192;
inline constexpr std::size_t parallel_pairs = std::size_t(1) << 21;
inline constexpr std::size_t pairs_per_thread = std::size_t(1) << 19;

template <typename P>
inline std::size_t scan_linear(const P& bad, std::size_t lo, std::size_t hi) {
    for (std::size_t j = lo; j < hi; ++j) {
        if (bad(j)) return j;
    }
    return hi;
}

template <typename P>
inline bool block_has_bad(const P& bad, std::size_t b) {
    unsigned int any = 0;
    for (std::size_t j = 0; j < scan_block; ++j) any |= static_cast<unsigned int>(bad(b + j));
    return any != 0;
}

template <typename P>
inline std::size_t scan_blocks(const P& bad, std::size_t lo, std::size_t hi) {
    std::size_t b = lo;
    for (; hi - b >= scan_block; b += scan_block) {
        if (block_has_bad(bad, b)) return scan_linear(bad, b, b + scan_block);
    }
    return scan_linear(bad, b, hi);
}

template <bool Vectorized, typename P>
inline std::size_t scan_range(const P& bad, std::size_t lo, std::size_t hi) {
    if constexpr (Vectorized) return scan_blocks(bad, lo, hi);
    else return scan_linear(bad, lo, hi);
}

template <bool Vectorized, typename P>
inline std::size_t scan_parallel(const P& bad, std::size_t lo, std::size_t hi, bool need_first) {
    const std::size_t pairs = hi - lo;
    const unsigned hw = std::thread::hardware_concurrency();
    std::size_t threads = hw ? hw : 1;
    if (threads > 8) threads = 8;
    if (threads > pairs / pairs_per_thread) threads = pairs / pairs_per_thread;
    if (threads < 2) return scan_range<Vectorized>(bad, lo, hi);
    std::atomic<std::size_t> best{hi};
    auto work = [&](std::size_t from, std::size_t to) {
        for (std::size_t b = from; b < to; b += pairs_per_thread / 8) {
            const std::size_t found = best.load(std::memory_order_relaxed);
            if (need_first ? b >= found : found != hi) return;
            const std::size_t e = to - b < pairs_per_thread / 8 ? to : b + pairs_per_thread / 8;
            const std::size_t at = scan_range<Vectorized>(bad, b, e);
            if (at == e) continue;
            std::size_t cur = best.load(std::memory_order_relaxed);
            while (at < cur && !best.compare_exchange_weak(cur, at, std::memory_order_relaxed)) {}
            return;
        }
    };
    std::vector<std::thread> pool;
    pool.reserve(threads - 1);
    const std::size_t chunk = pairs / threads;
    for (std::size_t t = 1; t < threads; ++t) {
        const std::size_t from = lo + t * chunk;
        const std::size_t to = t + 1 == threads ? hi : from + chunk;
        pool.emplace_back(work, from, to);
    }
    work(lo, lo + chunk);
    for (std::thread& th : pool) th.join();
    return best.load();
}

template <bool Vectorized, bool Parallel, typename P>
inline std::size_t first_bad_pair(const P& bad, std::size_t pairs, bool need_first) {
    const std::size_t head = pairs < head_pairs ? pairs : head_pairs;
    const std::size_t early = scan_linear(bad, 0, head);
    if (early != head || head == pairs) return early;
    std::size_t limit = pairs;
    if (pairs - head >= probe_min_pairs) {
        const std::size_t step = (pairs - head) / probe_count;
        for (std::size_t k = 1; k < probe_count; ++k) {
            const std::size_t at = head + k * step;
            if (bad(at)) {
                limit = at;
                break;
            }
        }
        if (limit != pairs && !need_first) return limit;
    }
    if constexpr (Parallel) {
        if (limit == pairs && pairs >= parallel_pairs) return scan_parallel<Vectorized>(bad, head, pairs, need_first);
    }
    return scan_range<Vectorized>(bad, head, limit);
}

template <typename T>
WALNUT_SORT_OUTLINE inline std::size_t sorted_until_index(const T* a, std::size_t n, bool descending, bool need_first) {
    if (n < 2) return n;
    const std::size_t pairs = n - 1;
    std::size_t at;
    if constexpr (has_fast_key_v<T>) {
        if (descending) at = first_bad_pair<true, true>(pair_test<T, true>{a}, pairs, need_first);
        else at = first_bad_pair<true, true>(pair_test<T, false>{a}, pairs, need_first);
    } else {
        if (descending) at = first_bad_pair<false, parallel_safe_v<T>>(total_pair_test<T, true>{a}, pairs, need_first);
        else at = first_bad_pair<false, parallel_safe_v<T>>(total_pair_test<T, false>{a}, pairs, need_first);
    }
    return at == pairs ? n : at + 1;
}

template <typename T>
WALNUT_SORT_OUTLINE inline void auto_sort(T* a, std::size_t n, bool descending, bool stable) {
    if (n < 2) return;
    if constexpr (std::is_same_v<T, bool>) {
        sort_bools(a, n, descending);
    } else if constexpr (is_plain_int_v<T> && algo::RadixKey<T>::supported) {
        if (counting_plain(a, n, descending, auto_counting_limit<T>(n))) return;
        if (n >= radix_threshold<T>()) {
            algo::radix_sort_lsd(a, n);
            if (descending) std::reverse(a, a + n);
            return;
        }
        comparison_sort(a, n, descending, false);
    } else if constexpr (std::is_floating_point_v<T> && algo::RadixKey<T>::supported) {
        if (n >= radix_threshold<T>()) {
            if (stable) radix_values(a, n, descending);
            else sort_hardware_floats(a, n, descending);
            return;
        }
        comparison_sort(a, n, descending, stable);
    } else if constexpr (is_wint<T>::value) {
        if constexpr (wint_bits<T>::value <= 32) {
            if (n >= 64 && counting_wint(a, n, descending, auto_counting_limit<T>(n))) return;
        }
        if constexpr (wint_bits<T>::value <= 64) {
            if (n >= radix_threshold<T>()) {
                radix_values(a, n, descending);
                return;
            }
        }
        comparison_sort(a, n, descending, stable);
    } else if constexpr (has_key_v<T>) {
        if (n >= radix_threshold<T>()) {
            radix_values(a, n, descending);
            return;
        }
        comparison_sort(a, n, descending, stable);
    } else {
        comparison_sort(a, n, descending, stable);
    }
}

template <typename T>
inline std::size_t adaptive_budget(std::size_t n) noexcept {
    if constexpr (has_fast_key_v<T> || has_key_v<T>) {
        return algo::kAdaptiveRadixRuns;
    } else {
        const std::size_t b = n / algo::kAdaptiveRunDivisor;
        return b < 4 ? 4 : b;
    }
}

template <typename T>
inline constexpr bool equal_means_identical_v = is_plain_int_v<T> || std::is_enum_v<T> || std::is_same_v<T, bool>;

template <typename T>
WALNUT_SORT_OUTLINE inline void adaptive_sort(T* a, std::size_t n, bool descending, bool stable) {
    if (n < 2) return;
    if constexpr (!std::is_same_v<T, bool>) {
        if (n > algo::kAdaptiveMinSize) {
            order_less<T> less{descending};
            const std::size_t budget = adaptive_budget<T>(n);
            bool done;
            if (stable && !equal_means_identical_v<T>) {
                done = algo::sort_presorted<true>(a, n, less, budget, [&](T* p, std::size_t m) { auto_sort(p, m, descending, true); });
            } else {
                done = algo::sort_presorted<false>(a, n, less, budget, [&](T* p, std::size_t m) { auto_sort(p, m, descending, stable); });
            }
            if (done) return;
        }
    }
    auto_sort(a, n, descending, stable);
}

template <typename N>
inline std::size_t count_of(const N& count) {
    const long long n = to_ll(count);
    return n > 0 ? static_cast<std::size_t>(n) : 0;
}

}  // namespace detail

template <typename T, typename N>
inline void sort(T* a, const N& count) {
    detail::auto_sort(a, detail::count_of(count), false, false);
}

template <typename T, typename N>
inline void sort_descending(T* a, const N& count) {
    detail::auto_sort(a, detail::count_of(count), true, false);
}

template <typename T, typename N>
inline void stable_sort(T* a, const N& count) {
    detail::adaptive_sort(a, detail::count_of(count), false, true);
}

template <typename T, typename N>
inline void stable_sort_descending(T* a, const N& count) {
    detail::adaptive_sort(a, detail::count_of(count), true, true);
}

template <typename T, typename N>
inline void sort_unstable(T* a, const N& count) {
    detail::auto_sort(a, detail::count_of(count), false, false);
}

template <typename T, typename N>
inline void sort_unstable_descending(T* a, const N& count) {
    detail::auto_sort(a, detail::count_of(count), true, false);
}

template <typename T, typename N>
inline void auto_sort(T* a, const N& count) {
    detail::adaptive_sort(a, detail::count_of(count), false, false);
}

template <typename T, typename N>
inline void auto_sort_descending(T* a, const N& count) {
    detail::adaptive_sort(a, detail::count_of(count), true, false);
}

template <typename T, typename N, typename C>
inline void auto_sort_with(T* a, const N& count, const C& comp) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return;
    auto less = [&comp](const T& x, const T& y) { return static_cast<bool>(comp(x, y)); };
    detail::algo::auto_sort(a, n, less);
}

template <typename T, typename N, typename C>
inline void sort_with(T* a, const N& count, const C& comp) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return;
    auto less = [&comp](const T& x, const T& y) { return static_cast<bool>(comp(x, y)); };
    detail::algo::pdq_sort(a, n, less);
}

template <typename T, typename N, typename C>
inline void stable_sort_with(T* a, const N& count, const C& comp) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return;
    auto less = [&comp](const T& x, const T& y) { return static_cast<bool>(comp(x, y)); };
    detail::algo::auto_stable_sort(a, n, less);
}

template <typename T, typename N, typename F>
inline void sort_by(T* a, const N& count, const F& key, bool descending) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return;
    using K = std::decay_t<decltype(key(a[0]))>;
    std::vector<K> keys;
    keys.reserve(n);
    for (std::size_t i = 0; i < n; ++i) keys.push_back(key(a[i]));
    detail::apply_order(a, detail::stable_order(keys.data(), n, descending));
}

template <typename T, typename N>
inline void radix_sort(T* a, const N& count) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return;
    if constexpr (detail::is_plain_int_v<T> && detail::algo::RadixKey<T>::supported) {
        detail::algo::radix_sort_lsd(a, n);
    } else if constexpr (detail::has_key_v<T>) {
        detail::radix_values(a, n, false);
    } else {
        detail::auto_sort(a, n, false, false);
    }
}

template <typename T, typename N>
inline void counting_sort(T* a, const N& count, bool descending) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return;
    const std::size_t limit = detail::explicit_counting_limit(n);
    if constexpr (std::is_same_v<T, bool>) {
        detail::sort_bools(a, n, descending);
        return;
    } else if constexpr (detail::is_plain_int_v<T>) {
        if (detail::counting_plain(a, n, descending, limit)) return;
    } else if constexpr (detail::is_wint<T>::value && detail::wint_bits<T>::value <= 32) {
        if (detail::counting_wint(a, n, descending, limit)) return;
    }
    if constexpr (detail::has_key_v<T>) detail::radix_values(a, n, descending);
    else detail::auto_sort(a, n, descending, false);
}

template <typename T, typename N>
inline bool is_sorted(const T* a, const N& count) {
    const std::size_t n = detail::count_of(count);
    return detail::sorted_until_index(a, n, false, false) == n;
}

template <typename T, typename N>
inline bool is_sorted_descending(const T* a, const N& count) {
    const std::size_t n = detail::count_of(count);
    return detail::sorted_until_index(a, n, true, false) == n;
}

template <typename T, typename N>
inline u64 sorted_until(const T* a, const N& count) {
    return u64(static_cast<unsigned long long>(detail::sorted_until_index(a, detail::count_of(count), false, true)));
}

template <typename T, typename N>
inline u64 sorted_until_descending(const T* a, const N& count) {
    return u64(static_cast<unsigned long long>(detail::sorted_until_index(a, detail::count_of(count), true, true)));
}

template <typename T, typename N, typename C>
inline bool is_sorted_with(const T* a, const N& count, const C& comp) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return true;
    return detail::first_bad_pair<false, false>(detail::comp_pair_test<T, C>{a, &comp}, n - 1, false) == n - 1;
}

template <typename T, typename N, typename C>
inline u64 sorted_until_with(const T* a, const N& count, const C& comp) {
    const std::size_t n = detail::count_of(count);
    if (n < 2) return u64(static_cast<unsigned long long>(n));
    const std::size_t at = detail::first_bad_pair<false, false>(detail::comp_pair_test<T, C>{a, &comp}, n - 1, true);
    return u64(static_cast<unsigned long long>(at == n - 1 ? n : at + 1));
}

}  // namespace sorting
}  // namespace walnut_rt

#undef WALNUT_SORT_OUTLINE

#endif  // WALNUT_SORT_HPP
