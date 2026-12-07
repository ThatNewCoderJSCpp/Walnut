#ifndef WALNUT_RANDOM_HPP
#define WALNUT_RANDOM_HPP

#include "walnut_runtime.hpp"
#include "fizmo/../../Source/Random/random_generator.hpp"

#include <cstdint>
#include <exception>
#include <string>
#include <unordered_set>
#include <type_traits>
#include <vector>

namespace walnut_rt {
namespace random {

template <typename T>
struct ops {};

struct api {};

template <typename Fn>
inline auto guarded(Fn&& fn) -> decltype(fn()) {
    try {
        return fn();
    } catch (const runtime_error&) {
        throw;
    } catch (const std::exception& e) {
        fail(e.what());
    }
}

template <typename W>
inline void check_bounds(const W& a, const W& b, const char* what) {
    if constexpr (is_int_v<W>) {
        if (a.is_special() || b.is_special()) fail(std::string(what) + ": the bounds must be ordinary numbers, not special values");
    } else if constexpr (is_float_v<W>) {
        if (!a.is_finite() || !b.is_finite()) fail(std::string(what) + ": the bounds must be finite numbers");
    }
}

template <typename W>
inline W int_between(const W& a, const W& b) {
    check_bounds(a, b, "random_int");
    if constexpr (is_int_v<W>) return W(guarded([&] { return fizmo::random_int(a.raw(), b.raw()); }));
    else return guarded([&] { return fizmo::random_int(a, b); });
}

template <typename W>
inline W int_any() {
    if constexpr (is_int_v<W>) return W(guarded([&] { return fizmo::random_int(W::raw_type::min(), W::raw_type::max()); }));
    else return fizmo::random_int<W>();
}

template <typename W>
inline W int_between_with(fizmo::RandomGenerator& g, const W& a, const W& b) {
    check_bounds(a, b, "random_int");
    if constexpr (is_int_v<W>) return W(g.random_int(a.raw(), b.raw()));
    else return g.random_int(a, b);
}

template <typename W>
inline W int_any_with(fizmo::RandomGenerator& g) {
    if constexpr (is_int_v<W>) return W(g.random_int(W::raw_type::min(), W::raw_type::max()));
    else return g.random_int<W>();
}

template <typename F>
inline F float_between(const F& a, const F& b) {
    check_bounds(a, b, "random_float");
    return guarded([&] { return fizmo::random_real_inclusive<F>(a, b); });
}

template <typename F>
inline F float_unit() {
    return guarded([&] { return fizmo::random_unit_inclusive<F>(); });
}

template <typename F>
inline F float_between_with(fizmo::RandomGenerator& g, const F& a, const F& b) {
    check_bounds(a, b, "random_float");
    return guarded([&] { return g.random_real_inclusive(a, b); });
}

template <typename F>
inline F float_unit_with(fizmo::RandomGenerator& g) {
    return guarded([&] { return g.random_unit_inclusive<F>(); });
}

template <typename F>
inline F decimal_step(long long k, const F& scale) {
    return F(k) / scale;
}

template <typename F>
struct float_is_signed : std::true_type {};

template <std::size_t TB, std::size_t MB>
struct float_is_signed<mp::floatmp<TB, MB, mp::sign::is_unsigned>> : std::false_type {};

template <typename F>
struct decimal_grid {
    static constexpr std::size_t mantissa = static_cast<std::size_t>(F::mantissa_bits);
    static constexpr std::size_t bits = mantissa + 6 <= 64 ? 64 : mantissa + 6 <= 128 ? 128 : mantissa + 6 <= 256 ? 256 : mantissa + 6 <= 512 ? 512 : mantissa + 6 <= 1024 ? 1024 : 2048;
    static_assert(mantissa + 6 <= bits, "random_float: no integer type is wide enough for this float type");
    using K = wint<bits, mp::sign::is_signed>;
    using R = typename K::raw_type;

    static constexpr unsigned long long all_decimals = (1ULL << (static_cast<std::size_t>(F::exponent_bits) - 1)) + static_cast<unsigned long long>(mantissa) + 2ULL;

    std::vector<F> factors;
    F limit;

    static F power_of_ten(unsigned long long n) {
        F result(1);
        F base(10);
        while (n != 0) {
            if ((n & 1ULL) != 0) result = result * base;
            n >>= 1;
            if (n != 0) base = base * base;
            if (!result.is_finite() || !base.is_finite()) return F::infinity();
        }
        return result;
    }

    explicit decimal_grid(unsigned long long digits) : limit(1) {
        for (std::size_t i = 0; i + 3 < bits; ++i) limit = limit * F(2);
        unsigned long long chunk = 1;
        while (chunk < (1ULL << 62) && power_of_ten(chunk * 2).is_finite()) chunk *= 2;
        const F big = power_of_ten(chunk);
        for (unsigned long long left = digits; left != 0;) {
            const unsigned long long step = left < chunk ? left : chunk;
            factors.push_back(step == chunk ? big : power_of_ten(step));
            left -= step;
        }
    }

    bool fits(const F& v) const {
        if (!v.is_finite() || !(v < limit)) return false;
        if constexpr (float_is_signed<F>::value) return -limit < v;
        else return true;
    }

    bool scaled(const F& x, F& out) const {
        out = x;
        for (const F& f : factors) {
            out = out * f;
            if (!fits(out)) return false;
        }
        return true;
    }

    F value(const R& k) const {
        F out = int_to_float<F>(K(k));
        for (const F& f : factors) out = out / f;
        return out;
    }

    R nearest(const F& s) const {
        R k = float_to_int<K>(s).raw();
        const F rest = s - int_to_float<F>(K(k));
        if (!(rest < F(0.5))) k = k + R(1);
        if constexpr (float_is_signed<F>::value) {
            if (!(-F(0.5) < rest)) k = k - R(1);
        }
        return k;
    }

    R first_at_least(const F& lo, R first, R last) const {
        while (first < last) {
            const R mid = first + (last - first) / R(2);
            if (value(mid) < lo) first = mid + R(1);
            else last = mid;
        }
        return first;
    }

    R last_at_most(const F& hi, R first, R last) const {
        while (first < last) {
            const R mid = first + (last - first + R(1)) / R(2);
            if (hi < value(mid)) last = mid - R(1);
            else first = mid;
        }
        return first;
    }

    R guess(const F& v, const R& floor_k, const R& ceil_k, const R& shift) const {
        F s;
        if (!scaled(v, s)) return floor_k;
        R k = nearest(s) + shift;
        if (k < floor_k) k = floor_k;
        if (ceil_k < k) k = ceil_k;
        return k;
    }

    R low_index(const F& lo, const R& floor_k, const R& ceil_k) const {
        const R a = guess(lo, floor_k, ceil_k, R(-8));
        const R b = guess(lo, floor_k, ceil_k, R(8));
        if ((a == floor_k || value(a) < lo) && !(value(b) < lo)) return first_at_least(lo, a, b);
        return first_at_least(lo, floor_k, ceil_k);
    }

    R high_index(const F& hi, const R& floor_k, const R& ceil_k) const {
        const R a = guess(hi, floor_k, ceil_k, R(-8));
        const R b = guess(hi, floor_k, ceil_k, R(8));
        if (!(hi < value(a)) && (b == ceil_k || hi < value(b))) return last_at_most(hi, a, b);
        return last_at_most(hi, floor_k, ceil_k);
    }
};

template <typename F, typename PickInt, typename PickReal>
inline F float_decimals_impl(const F& a, const F& b, unsigned long long digits, PickInt&& pick_int, PickReal&& pick_real) {
    check_bounds(a, b, "random_float");
    const F lo = b < a ? b : a;
    const F hi = b < a ? a : b;
    using G = decimal_grid<F>;
    using R = typename G::R;
    if (digits >= G::all_decimals) return pick_real(lo, hi);
    const G grid(digits);
    F slo, shi;
    if (grid.scaled(lo, slo) && grid.scaled(hi, shi)) {
        const R top = float_to_int<typename G::K>(grid.limit).raw();
        const R zero(0);
        R floor_k = zero - top;
        R ceil_k = top;
        if (!(lo < F(0))) floor_k = zero;
        if (!(F(0) < hi)) ceil_k = zero;
        const R low_k = grid.low_index(lo, floor_k, ceil_k);
        const R high_k = grid.high_index(hi, floor_k, ceil_k);
        if (high_k < low_k || grid.value(low_k) < lo || hi < grid.value(low_k)) fail("random_float: there is no number with " + std::to_string(digits) + " decimal places between the bounds");
        return grid.value(pick_int(low_k, high_k));
    }
    for (int attempt = 0; attempt < 64; ++attempt) {
        const F x = pick_real(lo, hi);
        if (x.is_zero()) return x;
        F s;
        if (!grid.scaled(x, s)) return x;
        const F r = grid.value(grid.nearest(s));
        if (!(r < lo) && !(hi < r)) return r;
    }
    return pick_real(lo, hi);
}

template <typename F>
inline F float_decimals(const F& a, const F& b, unsigned long long digits) {
    return float_decimals_impl(a, b, digits, [](const auto& l, const auto& h) { return fizmo::random_int(l, h); }, [](const F& l, const F& h) { return guarded([&] { return fizmo::random_real<F>(l, h); }); });
}

template <typename F>
inline F float_decimals_with(fizmo::RandomGenerator& g, const F& a, const F& b, unsigned long long digits) {
    return float_decimals_impl(a, b, digits, [&](const auto& l, const auto& h) { return g.random_int(l, h); }, [&](const F& l, const F& h) { return guarded([&] { return g.random_real(l, h); }); });
}

inline long long checked_length(long long length) {
    if (length < 0) fail("random_string: the length " + std::to_string(length) + " is negative");
    return length;
}

inline bool bool_any() { return fizmo::random_bool(); }
inline bool bool_chance(double p) { return fizmo::random_bool(p); }
inline char32_t char_any() { return fizmo::random_char(); }
inline char32_t char_between(char32_t lo, char32_t hi) { return guarded([&] { return fizmo::random_char(lo, hi); }); }
inline char32_t char_from(const std::string& alphabet) { return guarded([&] { return fizmo::random_char(alphabet); }); }
inline std::string string_of(long long length) { return fizmo::random_string(static_cast<std::size_t>(checked_length(length))); }
inline std::string string_from(long long length, const std::string& alphabet) { return guarded([&] { return fizmo::random_string(static_cast<std::size_t>(checked_length(length)), alphabet); }); }

inline bool bool_any_with(fizmo::RandomGenerator& g) { return g.random_bool(); }
inline bool bool_chance_with(fizmo::RandomGenerator& g, double p) { return g.random_bool(p); }
inline char32_t char_any_with(fizmo::RandomGenerator& g) { return g.random_char(); }
inline char32_t char_between_with(fizmo::RandomGenerator& g, char32_t lo, char32_t hi) { return guarded([&] { return g.random_char(lo, hi); }); }
inline char32_t char_from_with(fizmo::RandomGenerator& g, const std::string& alphabet) { return guarded([&] { return g.random_char(alphabet); }); }
inline std::string string_of_with(fizmo::RandomGenerator& g, long long length) { return g.random_string(static_cast<std::size_t>(checked_length(length))); }
inline std::string string_from_with(fizmo::RandomGenerator& g, long long length, const std::string& alphabet) { return guarded([&] { return g.random_string(static_cast<std::size_t>(checked_length(length)), alphabet); }); }

inline long long index_below(long long n) { return static_cast<long long>(fizmo::random_int<std::uint64_t>(0, static_cast<std::uint64_t>(n - 1))); }
inline long long index_below_with(fizmo::RandomGenerator& g, long long n) { return static_cast<long long>(g.below(static_cast<std::uint64_t>(n))); }

namespace charset {

struct span {
    char32_t lo;
    char32_t hi;
};

inline const std::vector<std::vector<span>>& groups() {
    static const std::vector<std::vector<span>> table = {
        { { U'a', U'z' } },
        { { U'A', U'Z' } },
        { { U'0', U'9' } },
        { { 0x21, 0x2F }, { 0x3A, 0x40 }, { 0x5B, 0x60 }, { 0x7B, 0x7E } },
        { { U' ', U' ' } },
        { { 0x03B1, 0x03C1 }, { 0x03C3, 0x03C9 } },
        { { 0x0391, 0x03A1 }, { 0x03A3, 0x03A9 } },
        { { 0x2190, 0x21FF } },
        { { 0x2200, 0x22FF } },
        { { 0x24, 0x24 }, { 0xA2, 0xA5 }, { 0x20A0, 0x20C0 } },
        { { 0x2500, 0x257F } },
    };
    return table;
}

inline const std::u32string& lookalikes() {
    static const std::u32string chars = U"0Oo1lI|ΑΒΕΖΗΙΚΜΝΟΡΤΥΧο";
    return chars;
}

inline const char* group_name(std::size_t g) {
    static const char* const names[] = { "lowercase", "uppercase", "digits", "symbols", "space", "greek_lower", "greek_upper", "arrows", "math", "currency", "box_drawing" };
    return g < sizeof(names) / sizeof(names[0]) ? names[g] : "unknown";
}

inline bool in_group(std::size_t g, char32_t c) {
    for (const span& r : groups()[g]) {
        if (c >= r.lo && c <= r.hi) return true;
    }
    return false;
}

inline std::size_t group_count() { return groups().size(); }

inline std::string build(unsigned long long mask, const std::string& extra, const std::string& removed, bool no_lookalikes) {
    std::u32string chars;
    for (std::size_t g = 0; g < group_count(); ++g) {
        if (((mask >> g) & 1ull) == 0) continue;
        for (const span& r : groups()[g]) {
            for (char32_t c = r.lo; c <= r.hi; ++c) chars.push_back(c);
        }
    }
    const std::u32string more = guarded([&] { return fizmo::detail::random_decode_utf8(extra); });
    chars.append(more);
    std::unordered_set<char32_t> drop;
    for (char32_t c : guarded([&] { return fizmo::detail::random_decode_utf8(removed); })) drop.insert(c);
    if (no_lookalikes) {
        for (char32_t c : lookalikes()) drop.insert(c);
    }
    std::unordered_set<char32_t> seen;
    std::string out;
    for (char32_t c : chars) {
        if (drop.count(c) != 0 || !seen.insert(c).second) continue;
        fizmo::detail::random_append_utf8(out, c);
    }
    return out;
}

inline long long size(const std::string& alphabet) {
    return static_cast<long long>(fizmo::detail::random_decode_utf8(alphabet).size());
}

inline bool contains(const std::string& alphabet, char32_t c) {
    return fizmo::detail::random_decode_utf8(alphabet).find(c) != std::u32string::npos;
}

template <typename Below>
inline std::string generate(const char* what, long long length, const std::string& alphabet, unsigned long long required, Below&& below) {
    if (length < 0) fail(std::string(what) + ": the length " + std::to_string(length) + " is negative");
    const std::u32string chars = fizmo::detail::random_decode_utf8(alphabet);
    if (chars.empty()) fail(std::string(what) + ": the CharSet is empty; turn groups on with with(...) or add characters with add(...)");
    std::vector<unsigned long long> member(chars.size(), 0);
    unsigned long long covered = 0;
    std::size_t needed = 0;
    for (std::size_t g = 0; g < group_count(); ++g) {
        if (((required >> g) & 1ull) == 0) continue;
        ++needed;
        bool any = false;
        for (std::size_t i = 0; i < chars.size(); ++i) {
            if (in_group(g, chars[i])) {
                member[i] |= 1ull << g;
                any = true;
            }
        }
        if (!any) fail(std::string(what) + ": CharGroup::" + group_name(g) + " is required, but none of its characters are left in the CharSet");
        covered |= 1ull << g;
    }
    if (static_cast<unsigned long long>(length) < needed) fail(std::string(what) + ": the length " + std::to_string(length) + " is too short to hold one character from each of the " + std::to_string(needed) + " required groups");
    std::vector<std::size_t> picks(static_cast<std::size_t>(length));
    for (unsigned long long attempt = 0; attempt < 1000000ull; ++attempt) {
        unsigned long long seen = 0;
        for (std::size_t i = 0; i < picks.size(); ++i) {
            picks[i] = static_cast<std::size_t>(below(static_cast<std::uint64_t>(chars.size())));
            seen |= member[picks[i]];
        }
        if ((seen & covered) == covered) {
            std::string out;
            for (std::size_t i : picks) fizmo::detail::random_append_utf8(out, chars[i]);
            for (std::size_t& i : picks) i = 0;
            return out;
        }
    }
    fail(std::string(what) + ": couldn't satisfy the required groups; make the string longer or require fewer groups");
}

} // namespace charset

inline std::string charset_build(unsigned long long mask, const std::string& extra, const std::string& removed, bool no_lookalikes) { return charset::build(mask, extra, removed, no_lookalikes); }
inline long long charset_size(const std::string& alphabet) { return guarded([&] { return charset::size(alphabet); }); }
inline bool charset_contains(const std::string& alphabet, char32_t c) { return guarded([&] { return charset::contains(alphabet, c); }); }
inline std::string string_charset(long long length, const std::string& alphabet, unsigned long long required) { return guarded([&] { return charset::generate("random_string", length, alphabet, required, [](std::uint64_t n) { return fizmo::detail::secure_below(n); }); }); }
inline std::string string_charset_with(fizmo::RandomGenerator& g, long long length, const std::string& alphabet, unsigned long long required) { return guarded([&] { return charset::generate("random_string", length, alphabet, required, [&](std::uint64_t n) { return g.below(n); }); }); }
inline char32_t char_charset(const std::string& alphabet) { return guarded([&] { return fizmo::detail::random_decode_utf8(charset::generate("random_char", 1, alphabet, 0, [](std::uint64_t n) { return fizmo::detail::secure_below(n); }))[0]; }); }
inline char32_t char_charset_with(fizmo::RandomGenerator& g, const std::string& alphabet) { return guarded([&] { return fizmo::detail::random_decode_utf8(charset::generate("random_char", 1, alphabet, 0, [&](std::uint64_t n) { return g.below(n); }))[0]; }); }

} // namespace random
} // namespace walnut_rt

#endif // WALNUT_RANDOM_HPP
