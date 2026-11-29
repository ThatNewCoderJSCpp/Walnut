#ifndef WALNUT_PARALLEL_HPP
#define WALNUT_PARALLEL_HPP

#include "walnut_collections.hpp"
#include "walnut_order.hpp"
#include "fizmo/../../Source/Arrays/common/threads/threads.hpp"
#include "fizmo/../../Source/Arrays/common/algorithms/parallel.hpp"
#include "fizmo/../../Source/Arrays/common/simd/simd.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <optional>
#include <type_traits>
#include <utility>

namespace walnut_rt {
namespace par {

struct controls {};

inline constexpr std::size_t npos = static_cast<std::size_t>(-1);
inline constexpr std::size_t auto_grain = std::size_t(1) << 18;
inline constexpr std::size_t callback_grain = std::size_t(1) << 12;
inline constexpr std::size_t stop_check = 1024;

inline std::atomic<unsigned>& thread_limit() noexcept {
    static std::atomic<unsigned> limit{0};
    return limit;
}

inline unsigned& nesting() noexcept {
    thread_local unsigned depth = 0;
    return depth;
}

struct nest_scope {
    nest_scope() noexcept { ++nesting(); }
    ~nest_scope() { --nesting(); }
    nest_scope(const nest_scope&) = delete;
    nest_scope& operator=(const nest_scope&) = delete;
};

template <typename N>
inline unsigned as_threads(const N& n) {
    if constexpr (std::is_integral_v<N>) return n > 0 ? static_cast<unsigned>(n) : 0u;
    else {
        const long long v = to_ll(n);
        return v > 0 ? static_cast<unsigned>(v > 64 ? 64 : v) : 0u;
    }
}

inline unsigned hardware_threads() noexcept {
    static const unsigned count = fizmo::arrays::threads::hardware_threads();
    return count;
}

inline unsigned workers_for(std::size_t n, std::size_t grain, unsigned requested) {
    if (requested == 0 && n < 2 * grain) return 1;
    if (nesting() > 0 || n == 0) return 1;
    unsigned t = requested ? requested : thread_limit().load(std::memory_order_relaxed);
    if (t == 0) t = hardware_threads();
    if (t > 64) t = 64;
    const std::size_t by_size = grain ? n / grain : n;
    if (by_size < t) t = static_cast<unsigned>(by_size);
    return t < 1 ? 1u : t;
}

template <typename C>
class busy_scope {
public:
    busy_scope(const C& c, bool writer) : m_c(c), m_writer(writer) {
        if constexpr (coll::is_order_tracked<C>::value) {
            if (!c.enter_parallel(writer)) coll::busy_fail(c.busy_state(), writer ? "a parallel operation tried to change it" : "a parallel operation tried to read it");
        }
    }
    ~busy_scope() {
        if constexpr (coll::is_order_tracked<C>::value) m_c.leave_parallel(m_writer);
    }
    busy_scope(const busy_scope&) = delete;
    busy_scope& operator=(const busy_scope&) = delete;

private:
    const C& m_c;
    bool m_writer;
};

template <typename C>
inline auto& raw(C& c) {
    if constexpr (coll::is_order_tracked<std::remove_const_t<C>>::value) return c.base_unchecked();
    else return c;
}

template <typename C>
inline auto elements(C& c) {
    using E = coll::element_t<std::remove_const_t<C>>;
    auto& b = raw(c);
    if constexpr (std::is_const_v<C>) return reinterpret_cast<const E*>(b.data());
    else return reinterpret_cast<E*>(b.data());
}

template <typename F>
inline F local_copy(const F& f) {
    return f;
}

template <typename Body>
inline void run(unsigned workers, std::size_t n, Body body) {
    if (workers <= 1) {
        std::atomic<bool> stop{false};
        nest_scope guard;
        body(std::size_t(0), std::size_t(0), n, stop);
        return;
    }
    std::atomic<bool> stop{false};
    fizmo::arrays::threads::run(workers, [&](std::size_t task) {
        nest_scope guard;
        const std::size_t lo = n * task / workers;
        const std::size_t hi = n * (task + 1) / workers;
        try {
            body(task, lo, hi, stop);
        } catch (...) {
            stop.store(true, std::memory_order_relaxed);
            throw;
        }
    });
}

template <typename F>
inline auto callable_for_worker(F& f) -> std::conditional_t<std::is_copy_constructible_v<std::decay_t<F>>, std::decay_t<F>, F&> {
    return f;
}

template <typename C, typename F, typename N = unsigned>
inline void for_each(C& c, F f, const N& threads = N(0)) {
    busy_scope<C> busy(c, true);
    auto* p = elements(c);
    const std::size_t n = raw(c).size();
    run(workers_for(n, callback_grain, as_threads(threads)), n, [&](std::size_t, std::size_t lo, std::size_t hi, std::atomic<bool>& stop) {
        auto&& g = callable_for_worker(f);
        for (std::size_t i = lo; i < hi; ++i) {
            if ((i - lo) % stop_check == 0 && stop.load(std::memory_order_relaxed)) return;
            g(p[i]);
        }
    });
    if constexpr (coll::is_order_tracked<C>::value) c.forget_order();
}

template <typename C, typename F, typename N = unsigned>
inline void for_each_indexed(C& c, F f, const N& threads = N(0)) {
    busy_scope<C> busy(c, true);
    auto* p = elements(c);
    const std::size_t n = raw(c).size();
    run(workers_for(n, callback_grain, as_threads(threads)), n, [&](std::size_t, std::size_t lo, std::size_t hi, std::atomic<bool>& stop) {
        auto&& g = callable_for_worker(f);
        for (std::size_t i = lo; i < hi; ++i) {
            if ((i - lo) % stop_check == 0 && stop.load(std::memory_order_relaxed)) return;
            g(u64(static_cast<unsigned long long>(i)), p[i]);
        }
    });
    if constexpr (coll::is_order_tracked<C>::value) c.forget_order();
}

template <typename C, typename F, typename N = unsigned>
inline void transform(C& c, F f, const N& threads = N(0)) {
    busy_scope<C> busy(c, true);
    auto* p = elements(c);
    const std::size_t n = raw(c).size();
    run(workers_for(n, callback_grain, as_threads(threads)), n, [&](std::size_t, std::size_t lo, std::size_t hi, std::atomic<bool>& stop) {
        auto&& g = callable_for_worker(f);
        for (std::size_t i = lo; i < hi; ++i) {
            if ((i - lo) % stop_check == 0 && stop.load(std::memory_order_relaxed)) return;
            p[i] = g(std::as_const(p[i]));
        }
    });
    if constexpr (coll::is_order_tracked<C>::value) c.forget_order();
}

struct ordered_less_fn {
    template <typename T>
    bool operator()(const T& a, const T& b) const { return sorting::ordered_less(a, b); }
};

template <typename Cmp>
struct shared_compare {
    const Cmp* cmp;
    template <typename T>
    bool operator()(const T& a, const T& b) const { return static_cast<bool>((*cmp)(a, b)); }
};

template <typename C, typename Cmp>
inline void sort_impl(C& c, const Cmp& cmp, unsigned threads, bool stable) {
    busy_scope<C> busy(c, true);
    auto* p = elements(c);
    const std::size_t n = raw(c).size();
    const unsigned t = nesting() > 0 ? 1u : threads;
    nest_scope guard;
    fizmo::arrays::algo::parallel_sort(p, n, cmp, t == 0 ? thread_limit().load(std::memory_order_relaxed) : t, stable);
}

template <typename C, typename N = unsigned>
inline void sort(C& c, const N& threads = N(0)) {
    sort_impl(c, ordered_less_fn{}, as_threads(threads), false);
    if constexpr (coll::is_order_tracked<C>::value) c.set_order_bits(coll::order_ascending | (raw(c).size() < 2 ? coll::order_descending : 0));
}

template <typename C, typename N = unsigned>
inline void stable_sort(C& c, const N& threads = N(0)) {
    sort_impl(c, ordered_less_fn{}, as_threads(threads), true);
    if constexpr (coll::is_order_tracked<C>::value) c.set_order_bits(coll::order_ascending | (raw(c).size() < 2 ? coll::order_descending : 0));
}

template <typename C, typename Cmp, typename N = unsigned>
inline void sort_with(C& c, Cmp cmp, const N& threads = N(0)) {
    sort_impl(c, shared_compare<Cmp>{&cmp}, as_threads(threads), false);
    if constexpr (coll::is_order_tracked<C>::value) c.forget_order();
}

template <typename C, typename Cmp, typename N = unsigned>
inline void stable_sort_with(C& c, Cmp cmp, const N& threads = N(0)) {
    sort_impl(c, shared_compare<Cmp>{&cmp}, as_threads(threads), true);
    if constexpr (coll::is_order_tracked<C>::value) c.forget_order();
}

template <typename E>
inline constexpr bool simd_friendly = fizmo::arrays::simd::accelerated<E>::value && !std::is_same_v<E, bool>;

template <typename E>
inline std::size_t count_range(const E* p, std::size_t n, const E& v) {
    if constexpr (simd_friendly<E>) return fizmo::arrays::simd::count(p, n, v);
    else {
        std::size_t c = 0;
        for (std::size_t i = 0; i < n; ++i) c += (p[i] == v) ? 1u : 0u;
        return c;
    }
}

template <typename E>
inline std::size_t find_range(const E* p, std::size_t n, const E& v) {
    if constexpr (simd_friendly<E>) {
        const std::size_t r = fizmo::arrays::simd::find(p, n, v);
        return r < n ? r : npos;
    } else {
        for (std::size_t i = 0; i < n; ++i) if (p[i] == v) return i;
        return npos;
    }
}

inline u64 as_index(std::size_t i) { return i == npos ? u64::undefined() : u64(static_cast<unsigned long long>(i)); }

template <typename C, typename V, typename N = unsigned>
inline u64 count(const C& c, const V& value, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    busy_scope<C> busy(c, false);
    const E* p = elements(c);
    const std::size_t n = raw(c).size();
    const E v = static_cast<E>(value);
    const unsigned t = workers_for(n, auto_grain, as_threads(threads));
    std::size_t parts[64] = {};
    run(t, n, [&](std::size_t task, std::size_t lo, std::size_t hi, std::atomic<bool>&) {
        parts[task] = count_range(p + lo, hi - lo, v);
    });
    std::size_t total = 0;
    for (unsigned i = 0; i < t; ++i) total += parts[i];
    return u64(static_cast<unsigned long long>(total));
}

template <typename C, typename V, typename N = unsigned>
inline u64 find(const C& c, const V& value, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    busy_scope<C> busy(c, false);
    const E* p = elements(c);
    const std::size_t n = raw(c).size();
    const E v = static_cast<E>(value);
    const unsigned t = workers_for(n, auto_grain, as_threads(threads));
    if (t <= 1) return as_index(find_range(p, n, v));
    std::atomic<std::size_t> best{npos};
    run(t, n, [&](std::size_t, std::size_t lo, std::size_t hi, std::atomic<bool>&) {
        for (std::size_t at = lo; at < hi; at += stop_check * 16) {
            if (best.load(std::memory_order_relaxed) < at) return;
            const std::size_t len = hi - at < stop_check * 16 ? hi - at : stop_check * 16;
            const std::size_t r = find_range(p + at, len, v);
            if (r != npos) {
                std::size_t cur = best.load(std::memory_order_relaxed);
                while (at + r < cur && !best.compare_exchange_weak(cur, at + r, std::memory_order_relaxed)) {}
                return;
            }
        }
    });
    return as_index(best.load());
}

template <typename C, typename V, typename N = unsigned>
inline bool contains(const C& c, const V& value, const N& threads = N(0)) {
    return !find(c, value, threads).is_undefined();
}

template <typename C, typename P, typename N = unsigned>
inline u64 count_if(const C& c, P pred, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    busy_scope<C> busy(c, false);
    const E* p = elements(c);
    const std::size_t n = raw(c).size();
    const unsigned t = workers_for(n, callback_grain, as_threads(threads));
    std::size_t parts[64] = {};
    run(t, n, [&](std::size_t task, std::size_t lo, std::size_t hi, std::atomic<bool>& stop) {
        auto&& g = callable_for_worker(pred);
        std::size_t k = 0;
        for (std::size_t i = lo; i < hi; ++i) {
            if ((i - lo) % stop_check == 0 && stop.load(std::memory_order_relaxed)) return;
            if (g(p[i])) ++k;
        }
        parts[task] = k;
    });
    std::size_t total = 0;
    for (unsigned i = 0; i < t; ++i) total += parts[i];
    return u64(static_cast<unsigned long long>(total));
}

template <typename C, typename P, typename N = unsigned>
inline u64 find_if(const C& c, P pred, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    busy_scope<C> busy(c, false);
    const E* p = elements(c);
    const std::size_t n = raw(c).size();
    const unsigned t = workers_for(n, callback_grain, as_threads(threads));
    std::atomic<std::size_t> best{npos};
    run(t, n, [&](std::size_t, std::size_t lo, std::size_t hi, std::atomic<bool>& stop) {
        auto&& g = callable_for_worker(pred);
        for (std::size_t i = lo; i < hi; ++i) {
            if ((i - lo) % stop_check == 0 && (stop.load(std::memory_order_relaxed) || best.load(std::memory_order_relaxed) < i)) return;
            if (g(p[i])) {
                std::size_t cur = best.load(std::memory_order_relaxed);
                while (i < cur && !best.compare_exchange_weak(cur, i, std::memory_order_relaxed)) {}
                return;
            }
        }
    });
    return as_index(best.load());
}

template <typename C, typename P, typename N = unsigned>
inline bool any_of(const C& c, P pred, const N& threads = N(0)) {
    return !find_if(c, std::move(pred), threads).is_undefined();
}

template <typename C, typename P, typename N = unsigned>
inline bool all_of(const C& c, P pred, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    return find_if(c, [pred](const E& x) mutable { return !static_cast<bool>(pred(x)); }, threads).is_undefined();
}

template <typename C, typename P, typename N = unsigned>
inline bool none_of(const C& c, P pred, const N& threads = N(0)) {
    return !any_of(c, std::move(pred), threads);
}

template <typename E>
inline E add_values(const E& a, const E& b) {
    if constexpr (is_int_v<E> || is_hardware_int_v<E>) return walnut_rt::op_add(a, b);
    else return a + b;
}

template <typename C, typename N = unsigned>
inline coll::element_t<C> sum(const C& c, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    busy_scope<C> busy(c, false);
    const E* p = elements(c);
    const std::size_t n = raw(c).size();
    const unsigned t = workers_for(n, auto_grain, as_threads(threads));
    if (n == 0) return E{};
    std::optional<E> parts[64];
    run(t, n, [&](std::size_t task, std::size_t lo, std::size_t hi, std::atomic<bool>&) {
        if (lo >= hi) return;
        E s = p[lo];
        for (std::size_t i = lo + 1; i < hi; ++i) s = add_values(s, p[i]);
        parts[task] = std::move(s);
    });
    std::optional<E> total;
    for (unsigned i = 0; i < t; ++i) {
        if (!parts[i]) continue;
        if (total) total = add_values(*total, *parts[i]);
        else total = std::move(parts[i]);
    }
    return total ? std::move(*total) : E{};
}

template <bool Max, typename C, typename N = unsigned>
inline u64 extreme_index(const C& c, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    busy_scope<C> busy(c, false);
    const E* p = elements(c);
    const std::size_t n = raw(c).size();
    if (n == 0) return u64::undefined();
    const unsigned t = workers_for(n, auto_grain, as_threads(threads));
    std::size_t parts[64];
    for (std::size_t& x : parts) x = npos;
    auto better = [](const E& a, const E& b) { return Max ? sorting::ordered_less(b, a) : sorting::ordered_less(a, b); };
    run(t, n, [&](std::size_t task, std::size_t lo, std::size_t hi, std::atomic<bool>&) {
        if (lo >= hi) return;
        std::size_t k = lo;
        for (std::size_t i = lo + 1; i < hi; ++i) if (better(p[i], p[k])) k = i;
        parts[task] = k;
    });
    std::size_t k = npos;
    for (unsigned i = 0; i < t; ++i) {
        if (parts[i] == npos) continue;
        if (k == npos || better(p[parts[i]], p[k])) k = parts[i];
    }
    return as_index(k);
}

template <typename C, typename N = unsigned>
inline u64 min_index(const C& c, const N& threads = N(0)) { return extreme_index<false>(c, threads); }

template <typename C, typename N = unsigned>
inline u64 max_index(const C& c, const N& threads = N(0)) { return extreme_index<true>(c, threads); }

template <typename C, typename V, typename F, typename N = unsigned>
inline coll::element_t<C> reduce(const C& c, const V& init, F combine, const N& threads = N(0)) {
    using E = coll::element_t<C>;
    busy_scope<C> busy(c, false);
    const E* p = elements(c);
    const std::size_t n = raw(c).size();
    E acc = static_cast<E>(init);
    if (n == 0) return acc;
    const unsigned t = workers_for(n, callback_grain, as_threads(threads));
    std::optional<E> parts[64];
    run(t, n, [&](std::size_t task, std::size_t lo, std::size_t hi, std::atomic<bool>& stop) {
        if (lo >= hi) return;
        auto&& g = callable_for_worker(combine);
        E part = p[lo];
        for (std::size_t i = lo + 1; i < hi; ++i) {
            if ((i - lo) % stop_check == 0 && stop.load(std::memory_order_relaxed)) return;
            part = g(std::as_const(part), p[i]);
        }
        parts[task] = std::move(part);
    });
    for (unsigned i = 0; i < t; ++i) if (parts[i]) acc = combine(std::as_const(acc), std::as_const(*parts[i]));
    return acc;
}

template <typename E>
struct pointer_view {
    using value_type = E;
    const E* p;
    std::size_t n;
    const E* data() const noexcept { return p; }
    std::size_t size() const noexcept { return n; }
};

template <typename E, typename N>
inline pointer_view<E> view_of(const E* p, const N& n) { return pointer_view<E>{p, coll::order_detail::as_size(n)}; }

template <typename E, typename N, typename V>
inline u64 find_ptr(const E* p, const N& n, const V& value) { return par::find(view_of(p, n), value); }

template <typename E, typename N, typename V>
inline bool contains_ptr(const E* p, const N& n, const V& value) { return par::contains(view_of(p, n), value); }

template <typename E, typename N, typename V>
inline u64 count_ptr(const E* p, const N& n, const V& value) { return par::count(view_of(p, n), value); }

template <bool Max, typename E, typename N>
inline u64 extreme_ptr(const E* p, const N& count) {
    const std::size_t n = coll::order_detail::as_size(count);
    if (n == 0) return u64::undefined();
    std::size_t k = 0;
    for (std::size_t i = 1; i < n; ++i) {
        if (Max ? static_cast<bool>(p[k] < p[i]) : static_cast<bool>(p[i] < p[k])) k = i;
    }
    return u64(static_cast<unsigned long long>(k));
}

template <typename E, typename N>
inline u64 min_index_ptr(const E* p, const N& n) { return extreme_ptr<false>(p, n); }

template <typename E, typename N>
inline u64 max_index_ptr(const E* p, const N& n) { return extreme_ptr<true>(p, n); }

template <typename E, typename N>
inline E sum_ptr(const E* p, const N& count) {
    const std::size_t n = coll::order_detail::as_size(count);
    if (n == 0) return E();
    E total = p[0];
    for (std::size_t i = 1; i < n; ++i) total = add_values(total, p[i]);
    return total;
}

template <typename N>
inline void set_thread_limit(const N& n) { thread_limit().store(as_threads(n), std::memory_order_relaxed); }

inline u64 get_thread_limit() {
    const unsigned t = thread_limit().load(std::memory_order_relaxed);
    return u64(static_cast<unsigned long long>(t ? t : hardware_threads()));
}

}  // namespace par
}  // namespace walnut_rt

#endif // WALNUT_PARALLEL_HPP
