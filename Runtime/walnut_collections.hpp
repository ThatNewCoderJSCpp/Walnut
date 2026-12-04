#ifndef WALNUT_COLLECTIONS_HPP
#define WALNUT_COLLECTIONS_HPP

#include "walnut_runtime.hpp"
#include "walnut_order.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

namespace walnut_rt {
namespace coll {

struct bool_cell {
    bool value = false;
    bool_cell() = default;
    bool_cell(bool b) : value(b) {}
    operator bool() const { return value; }
};

template <typename T> struct cell_of { using type = T; };
template <> struct cell_of<bool> { using type = bool_cell; };

inline constexpr std::uint8_t order_unknown    = 0;
inline constexpr std::uint8_t order_ascending  = 1;
inline constexpr std::uint8_t order_descending = 2;
inline constexpr std::uint8_t order_both       = 3;

inline constexpr std::uint32_t order_mask   = 0x3u;
inline constexpr std::uint32_t busy_writer  = 0x100u;
inline constexpr std::uint32_t busy_writers = 0xFF00u;
inline constexpr std::uint32_t busy_reader  = 0x10000u;
inline constexpr std::uint32_t busy_readers = 0xFFFF0000u;
inline constexpr std::uint32_t busy_any     = busy_writers | busy_readers;

inline std::string busy_text(std::uint32_t state, const char* what) {
    const bool writing = (state & busy_writers) != 0;
    return std::string("collection error: ") + what + " while " + (writing ? "a parallel operation is changing its elements" : "a parallel operation is reading it")
         + "; wait for the parallel operation to finish, or use a separate collection for each thread";
}

#if defined(__GNUC__) || defined(__clang__)
[[noreturn]] __attribute__((noinline, cold))
#else
[[noreturn]]
#endif
inline void busy_halt(std::uint32_t state, const char* what) noexcept {
    halt(safety::where_now() + busy_text(state, what));
}

#if defined(__GNUC__) || defined(__clang__)
[[noreturn]] __attribute__((noinline, cold))
#else
[[noreturn]]
#endif
inline void busy_fail(std::uint32_t state, const char* what) {
    fail(busy_text(state, what));
}

class order_flag {
public:
    order_flag() noexcept = default;
    explicit order_flag(std::uint8_t bits) noexcept : m_bits(static_cast<std::uint8_t>(bits & order_mask)) {}
    order_flag(const order_flag& other) noexcept : m_bits(other.get()) {}
    order_flag& operator=(const order_flag& other) noexcept {
        set(other.get());
        return *this;
    }

#if defined(__GNUC__) || defined(__clang__)
    std::uint8_t get() const noexcept { return __atomic_load_n(&m_bits, __ATOMIC_RELAXED); }
#else
    std::uint8_t get() const noexcept { return m_bits; }
#endif
    WALNUT_FORCE_INLINE std::uint8_t plain() const noexcept { return m_bits; }
    std::uint32_t busy() const noexcept { return m_busy.load(std::memory_order_relaxed); }
    std::uint32_t raw() const noexcept { return busy() | get(); }

    void set(std::uint8_t bits) const noexcept {
        const std::uint8_t want = static_cast<std::uint8_t>(bits & order_mask);
        if (get() != want) store(want);
    }

    void clear() const noexcept {
        if (get() != 0) store(0);
    }

    bool try_enter(bool writer) const noexcept {
        std::uint32_t cur = m_busy.load(std::memory_order_relaxed);
        for (;;) {
            if (writer ? (cur & busy_any) != 0 : (cur & busy_writers) != 0) return false;
            if (!writer && (cur & busy_readers) == busy_readers) return false;
            if (m_busy.compare_exchange_weak(cur, cur + (writer ? busy_writer : busy_reader), std::memory_order_acquire, std::memory_order_relaxed)) return true;
        }
    }

    void leave(bool writer) const noexcept { m_busy.fetch_sub(writer ? busy_writer : busy_reader, std::memory_order_release); }

private:
#if defined(__GNUC__) || defined(__clang__)
    void store(std::uint8_t v) const noexcept { __atomic_store_n(&m_bits, v, __ATOMIC_RELAXED); }
#else
    void store(std::uint8_t v) const noexcept { m_bits = v; }
#endif

    mutable std::uint8_t m_bits = 0;
    mutable std::atomic<std::uint32_t> m_busy{0};
};

namespace order_detail {

template <typename E, typename = void>
struct comparable : std::false_type {};

template <typename E>
struct comparable<E, std::void_t<decltype(static_cast<bool>(std::declval<const E&>() < std::declval<const E&>()))>> : std::true_type {};

template <typename C>
struct is_std_vector : std::false_type {};

template <typename E, typename A>
struct is_std_vector<std::vector<E, A>> : std::true_type {};

template <typename N>
inline std::size_t as_size(const N& n) {
    if constexpr (std::is_integral_v<N>) return static_cast<std::size_t>(n);
    else {
        const long long v = to_ll(n);
        return v > 0 ? static_cast<std::size_t>(v) : 0;
    }
}

}  // namespace order_detail

template <typename Base>
class order_tracked : public Base {
public:
    using base_type = Base;
    using Base::Base;

    order_tracked() : Base() {}
    order_tracked(const Base& b) : Base(b) {}
    order_tracked(Base&& b) noexcept(std::is_nothrow_move_constructible_v<Base>) : Base(std::move(b)) {}
    order_tracked(const order_tracked& other) : Base(static_cast<const Base&>(other)), m_order(other.m_order) {}
    order_tracked(order_tracked&& other) noexcept(std::is_nothrow_move_constructible_v<Base>)
        : Base(std::move(static_cast<Base&>(other))), m_order(other.m_order) {
        other.reset_order();
    }

    order_tracked& operator=(const order_tracked& other) {
        if (this != &other) {
            Base::operator=(static_cast<const Base&>(other));
            m_order = other.m_order;
        }
        return *this;
    }

    order_tracked& operator=(order_tracked&& other) noexcept(std::is_nothrow_move_assignable_v<Base>) {
        if (this != &other) {
            Base::operator=(std::move(static_cast<Base&>(other)));
            m_order = other.m_order;
            other.reset_order();
        }
        return *this;
    }

    order_tracked& operator=(const Base& b) {
        Base::operator=(b);
        reset_order();
        return *this;
    }

    order_tracked& operator=(Base&& b) {
        Base::operator=(std::move(b));
        reset_order();
        return *this;
    }

    std::uint8_t order_bits() const noexcept { return m_order.get(); }
    void set_order_bits(std::uint8_t bits) const noexcept { m_order.set(bits); }
    void forget_order() const noexcept { m_order.clear(); }
    void reset_order() const noexcept { m_order.set(untracked().empty() ? order_both : order_unknown); }

    WALNUT_FORCE_INLINE void guard_structure(const char* what = "it was resized or rearranged") const {
        const std::uint32_t v = m_order.busy();
        if (WALNUT_UNLIKELY(v != 0)) busy_fail(v, what);
    }

    WALNUT_FORCE_INLINE void touch() const {
#if defined(WALNUT_CHECK_PARALLEL)
        const std::uint32_t v = m_order.raw();
        if (WALNUT_UNLIKELY(v != 0)) touch_slow(v);
#else
        if (WALNUT_UNLIKELY(m_order.plain() != 0)) m_order.clear();
#endif
    }

    bool enter_parallel(bool writer) const noexcept { return m_order.try_enter(writer); }
    void leave_parallel(bool writer) const noexcept { m_order.leave(writer); }
    std::uint32_t busy_state() const noexcept { return m_order.busy(); }

    Base& base_unchecked() noexcept { return *this; }
    const Base& base_unchecked() const noexcept { return *this; }

    Base& untracked() {
        guard_structure();
        return *this;
    }
    const Base& untracked() const noexcept { return *this; }

    template <typename B = Base> WALNUT_FORCE_INLINE auto data() -> decltype(std::declval<B&>().data()) { touch(); return B::data(); }
    template <typename B = Base> auto data() const -> decltype(std::declval<const B&>().data()) { return B::data(); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto begin() -> decltype(std::declval<B&>().begin()) { touch(); return B::begin(); }
    template <typename B = Base> auto begin() const -> decltype(std::declval<const B&>().begin()) { return B::begin(); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto end() -> decltype(std::declval<B&>().end()) { touch(); return B::end(); }
    template <typename B = Base> auto end() const -> decltype(std::declval<const B&>().end()) { return B::end(); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto rbegin() -> decltype(std::declval<B&>().rbegin()) { touch(); return B::rbegin(); }
    template <typename B = Base> auto rbegin() const -> decltype(std::declval<const B&>().rbegin()) { return B::rbegin(); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto rend() -> decltype(std::declval<B&>().rend()) { touch(); return B::rend(); }
    template <typename B = Base> auto rend() const -> decltype(std::declval<const B&>().rend()) { return B::rend(); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto front() -> decltype(std::declval<B&>().front()) { touch(); return B::front(); }
    template <typename B = Base> auto front() const -> decltype(std::declval<const B&>().front()) { return B::front(); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto back() -> decltype(std::declval<B&>().back()) { touch(); return B::back(); }
    template <typename B = Base> auto back() const -> decltype(std::declval<const B&>().back()) { return B::back(); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto at(std::size_t i) -> decltype(std::declval<B&>().at(i)) { touch(); return B::at(i); }
    template <typename B = Base> auto at(std::size_t i) const -> decltype(std::declval<const B&>().at(i)) { return B::at(i); }
    template <typename B = Base> WALNUT_FORCE_INLINE auto operator[](std::size_t i) -> decltype(std::declval<B&>()[i]) { touch(); return B::operator[](i); }
    template <typename B = Base> auto operator[](std::size_t i) const -> decltype(std::declval<const B&>()[i]) { return B::operator[](i); }

    template <typename... A>
    WALNUT_FORCE_INLINE decltype(auto) push_back(A&&... args) {
        const std::uint8_t before = structural_bits("an element was added");
        if constexpr (order_detail::is_std_vector<Base>::value) {
            if (WALNUT_LIKELY(Base::data() + Base::size() != Base::data() + Base::capacity())) Base::push_back(std::forward<A>(args)...);
            else grow_and_add(std::forward<A>(args)...);
            if (before != order_unknown) check_back(before);
            return;
        }
        if constexpr (std::is_void_v<decltype(std::declval<Base&>().push_back(std::forward<A>(args)...))>) {
            Base::push_back(std::forward<A>(args)...);
            if (before != order_unknown) check_back(before);
        } else {
            decltype(auto) result = Base::push_back(std::forward<A>(args)...);
            if (before != order_unknown) check_back(before);
            return result;
        }
    }

    template <typename... A>
    WALNUT_FORCE_INLINE decltype(auto) emplace_back(A&&... args) {
        const std::uint8_t before = structural_bits("an element was added");
        if constexpr (order_detail::is_std_vector<Base>::value) {
            if (WALNUT_LIKELY(Base::data() + Base::size() != Base::data() + Base::capacity())) Base::emplace_back(std::forward<A>(args)...);
            else grow_and_add(std::forward<A>(args)...);
            if (before != order_unknown) check_back(before);
            return Base::back();
        }
        if constexpr (std::is_void_v<decltype(std::declval<Base&>().emplace_back(std::forward<A>(args)...))>) {
            Base::emplace_back(std::forward<A>(args)...);
            if (before != order_unknown) check_back(before);
        } else {
            decltype(auto) result = Base::emplace_back(std::forward<A>(args)...);
            if (before != order_unknown) check_back(before);
            return result;
        }
    }

    template <typename... A>
    WALNUT_FORCE_INLINE decltype(auto) push_front(A&&... args) {
        const std::uint8_t before = structural_bits("an element was added");
        if constexpr (std::is_void_v<decltype(std::declval<Base&>().push_front(std::forward<A>(args)...))>) {
            Base::push_front(std::forward<A>(args)...);
            if (before != order_unknown) check_front(before);
        } else {
            decltype(auto) result = Base::push_front(std::forward<A>(args)...);
            if (before != order_unknown) check_front(before);
            return result;
        }
    }

    template <typename... A>
    decltype(auto) insert(A&&... args) {
        guard_structure("an element was inserted");
        forget_order();
        return Base::insert(std::forward<A>(args)...);
    }

    template <typename... A>
    decltype(auto) emplace(A&&... args) {
        guard_structure("an element was inserted");
        forget_order();
        return Base::emplace(std::forward<A>(args)...);
    }

    template <typename... A>
    void assign(A&&... args) {
        guard_structure("it was assigned");
        Base::assign(std::forward<A>(args)...);
        reset_order();
    }

    template <typename N, typename... A>
    decltype(auto) resize(const N& count, A&&... args) {
        guard_structure("it was resized");
        if (order_detail::as_size(count) > untracked().size()) forget_order();
        return Base::resize(count, std::forward<A>(args)...);
    }

    void clear() {
        guard_structure("it was cleared");
        Base::clear();
        set_order_bits(order_both);
    }

    template <typename... A>
    void fill(A&&... args) {
        guard_structure("it was filled");
        Base::fill(std::forward<A>(args)...);
        set_order_bits(order_both);
    }

    template <typename... A>
    void reverse(A&&... args) {
        const std::uint8_t before = structural_bits("it was reversed");
        Base::reverse(std::forward<A>(args)...);
        set_order_bits(sizeof...(A) == 0 ? static_cast<std::uint8_t>(((before & order_ascending) << 1) | ((before & order_descending) >> 1)) : order_unknown);
    }

    template <typename... A>
    void sort(A&&... args) {
        guard_structure("it was sorted");
        Base::sort(std::forward<A>(args)...);
        set_order_bits(sizeof...(A) == 0 ? order_ascending : order_unknown);
    }

    void swap(order_tracked& other) {
        guard_structure("it was swapped");
        other.guard_structure("it was swapped");
        Base::swap(static_cast<Base&>(other));
        const std::uint8_t mine = order_bits();
        set_order_bits(other.order_bits());
        other.set_order_bits(mine);
    }

#define WALNUT_GUARDED_KEEP(name) \
    template <typename B = Base, typename... A> \
    WALNUT_FORCE_INLINE auto name(A&&... args) -> decltype(std::declval<B&>().name(std::forward<A>(args)...)) { \
        guard_structure("it was resized"); \
        return Base::name(std::forward<A>(args)...); \
    }

#define WALNUT_GUARDED_FORGET(name) \
    template <typename B = Base, typename... A> \
    WALNUT_FORCE_INLINE auto name(A&&... args) -> decltype(std::declval<B&>().name(std::forward<A>(args)...)) { \
        guard_structure("it was rearranged"); \
        forget_order(); \
        return Base::name(std::forward<A>(args)...); \
    }

    WALNUT_GUARDED_KEEP(pop_back)
    WALNUT_GUARDED_KEEP(pop_front)
    WALNUT_GUARDED_KEEP(pop)
    WALNUT_GUARDED_KEEP(pop_back_count)
    WALNUT_GUARDED_KEEP(pop_front_count)
    WALNUT_GUARDED_KEEP(remove_back)
    WALNUT_GUARDED_KEEP(remove_front)
    WALNUT_GUARDED_KEEP(remove_range)
    WALNUT_GUARDED_KEEP(remove)
    WALNUT_GUARDED_KEEP(erase)
    WALNUT_GUARDED_KEEP(pop_back_n)
    WALNUT_GUARDED_KEEP(reserve)
    WALNUT_GUARDED_KEEP(reserve_more)
    WALNUT_GUARDED_KEEP(ensure_capacity)
    WALNUT_GUARDED_KEEP(try_reserve)
    WALNUT_GUARDED_KEEP(shrink)
    WALNUT_GUARDED_KEEP(shrink_to_fit)
    WALNUT_GUARDED_KEEP(deallocate)
    WALNUT_GUARDED_KEEP(release)
    WALNUT_GUARDED_KEEP(remove_by_value)
    WALNUT_GUARDED_KEEP(pop_by_value)
    WALNUT_GUARDED_FORGET(pop_unordered)
    WALNUT_GUARDED_FORGET(pop_at_unordered)
    WALNUT_GUARDED_FORGET(remove_unordered)
    WALNUT_GUARDED_FORGET(remove_at_unordered)
    WALNUT_GUARDED_FORGET(pop_if_unordered)
    WALNUT_GUARDED_FORGET(remove_if_unordered)
    WALNUT_GUARDED_FORGET(pop_by_value_unordered)
    WALNUT_GUARDED_FORGET(remove_by_value_unordered)
    WALNUT_GUARDED_FORGET(insert_unordered)
    WALNUT_GUARDED_FORGET(resize_uninit)
    WALNUT_GUARDED_FORGET(copy_within)
    WALNUT_GUARDED_FORGET(move_within)
    WALNUT_GUARDED_FORGET(swap_ranges)
    WALNUT_GUARDED_FORGET(replace_by_value)
    WALNUT_GUARDED_FORGET(replace_at)
    WALNUT_GUARDED_FORGET(rotate_left)
    WALNUT_GUARDED_FORGET(rotate_right)
    WALNUT_GUARDED_FORGET(shuffle)
    WALNUT_GUARDED_FORGET(unsecure_shuffle)
    WALNUT_GUARDED_FORGET(take_range)

#undef WALNUT_GUARDED_KEEP
#undef WALNUT_GUARDED_FORGET

private:
    template <typename... A>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    void grow_and_add(A&&... args) {
        typename Base::value_type made(std::forward<A>(args)...);
        const std::size_t cap = Base::capacity();
        Base::reserve(cap < 4 ? 4 : cap * 2);
        Base::push_back(std::move(made));
    }

    WALNUT_FORCE_INLINE std::uint8_t structural_bits(const char* what) const {
        const std::uint32_t v = m_order.busy();
        if (WALNUT_UNLIKELY(v != 0)) busy_fail(v, what);
        return m_order.get();
    }

#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    void touch_slow(std::uint32_t v) const {
        if (v & busy_writers) busy_halt(v, "its elements were reached through the collection");
        m_order.clear();
    }

    template <bool AtBack>
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((noinline))
#endif
    void check_end(std::uint8_t before) {
        if (before == order_unknown) return;
        const Base& self = untracked();
        const std::size_t n = self.size();
        if (n <= 1) {
            set_order_bits(order_both);
            return;
        }
        using E = std::decay_t<decltype(self[0])>;
        if constexpr (order_detail::comparable<E>::value) {
            const E& added = AtBack ? self[n - 1] : self[0];
            const E& next = AtBack ? self[n - 2] : self[1];
            const E& low = AtBack ? next : added;
            const E& high = AtBack ? added : next;
            std::uint8_t bits = before;
            if (sorting::ordered_less(high, low)) bits &= static_cast<std::uint8_t>(~order_ascending);
            if (sorting::ordered_greater(high, low)) bits &= static_cast<std::uint8_t>(~order_descending);
            set_order_bits(bits);
        } else {
            set_order_bits(order_unknown);
        }
    }

    void check_back(std::uint8_t before) { check_end<true>(before); }
    void check_front(std::uint8_t before) { check_end<false>(before); }

    order_flag m_order{base_unchecked().empty() ? order_both : order_unknown};
};

template <typename T>
using vector = order_tracked<std::vector<typename cell_of<T>::type>>;

template <typename C, typename = void>
struct is_order_tracked : std::false_type {};

template <typename C>
struct is_order_tracked<C, std::void_t<decltype(std::declval<const C&>().order_bits())>> : std::true_type {};

template <typename C>
inline auto& untracked(C& c) {
    if constexpr (is_order_tracked<std::remove_const_t<C>>::value) return c.untracked();
    else return c;
}

template <typename C>
inline u32 order_bits(const C& c) {
    if constexpr (is_order_tracked<C>::value) return u32(static_cast<unsigned long long>(c.order_bits()));
    else return u32(0ULL);
}

template <typename C, typename I>
inline void remember_order(const C& c, const I& bits) {
    if constexpr (is_order_tracked<C>::value) c.set_order_bits(static_cast<std::uint8_t>(to_ll(bits) & order_both));
}

template <typename C>
inline void forget_order(C& c) {
    if constexpr (is_order_tracked<C>::value) c.forget_order();
}

template <typename C>
WALNUT_FORCE_INLINE auto& raw_base(C& c) {
    if constexpr (is_order_tracked<std::remove_const_t<C>>::value) return c.base_unchecked();
    else return c;
}

template <typename I>
WALNUT_FORCE_INLINE std::size_t loop_index(const I& i) {
    if constexpr (std::is_integral_v<I>) return static_cast<std::size_t>(i);
    else return static_cast<std::size_t>(i.magnitude().to_u64());
}

template <typename I, typename C>
WALNUT_FORCE_INLINE bool below_size(const I& i, const C& c) {
    const std::size_t n = raw_base(c).size();
    if constexpr (std::is_integral_v<I>) return i >= 0 && static_cast<std::size_t>(i) < n;
    else {
        if (WALNUT_UNLIKELY(i.is_special() || i.is_negative())) return static_cast<bool>(i < I(static_cast<unsigned long long>(n)));
        return static_cast<std::size_t>(i.magnitude().to_u64()) < n;
    }
}

template <typename C>
WALNUT_FORCE_INLINE void touch_if_nonempty(C& c) {
    if constexpr (is_order_tracked<std::remove_const_t<C>>::value && !std::is_const_v<C>) {
        if (!c.base_unchecked().empty()) c.touch();
    }
}

template <typename E> struct element_of { using type = E; };
template <> struct element_of<bool_cell> { using type = bool; };

template <typename C>
using element_t = typename element_of<typename C::value_type>::type;

template <typename C>
inline auto data(C& c) {
    using E = element_t<std::remove_const_t<C>>;
    if constexpr (std::is_const_v<C>) return reinterpret_cast<const E*>(c.data());
    else return reinterpret_cast<E*>(c.data());
}

template <typename C, typename I>
WALNUT_FORCE_INLINE auto& fast_at(C& c, const I& i) {
    using E = element_t<std::remove_const_t<C>>;
    auto& b = raw_base(c);
    if constexpr (std::is_const_v<C>) return reinterpret_cast<const E*>(b.data())[loop_index(i)];
    else return reinterpret_cast<E*>(b.data())[loop_index(i)];
}

template <typename I>
#if defined(__GNUC__) || defined(__clang__)
[[noreturn]] __attribute__((noinline, cold))
#else
[[noreturn]]
#endif
inline void index_fail(const I& i, std::size_t n, const safety::site& where) {
    std::string at;
    if constexpr (std::is_integral_v<I>) at = std::to_string(i);
    else at = std::to_string(to_ll(i));
    safety::use_site(where);
    halt(safety::where_now() + "index " + at + " is outside the collection's " + std::to_string(n) + " item" + (n == 1 ? "" : "s"));
}

template <typename C, typename I>
WALNUT_FORCE_INLINE std::size_t slot(const C& c, const I& i, const safety::site& where = safety::site{}) noexcept {
#if defined(WALNUT_CHECK_BOUNDS)
    if (WALNUT_UNLIKELY(!below_size(i, c))) index_fail(i, raw_base(c).size(), where);
#else
    (void)c;
    (void)where;
#endif
    return loop_index(i);
}

template <typename C, typename I>
WALNUT_FORCE_INLINE void check_bounds(const C& c, const I& i) noexcept {
    (void)slot(c, i);
}

template <typename C, typename I>
WALNUT_FORCE_INLINE const auto& read_at(const C& c, const I& i, const safety::site& where = safety::site{}) noexcept {
    using E = element_t<std::remove_const_t<C>>;
#if defined(WALNUT_CHECK_PARALLEL)
    if constexpr (is_order_tracked<std::remove_const_t<C>>::value) {
        const std::uint32_t v = c.busy_state();
        if (WALNUT_UNLIKELY((v & busy_writers) != 0)) busy_halt(v, "its elements were reached through the collection");
    }
#endif
    const std::size_t k = slot(c, i, where);
    return reinterpret_cast<const E*>(raw_base(c).data())[k];
}

template <typename C, typename I>
WALNUT_FORCE_INLINE auto& write_at(C& c, const I& i, const safety::site& where = safety::site{}) noexcept {
    if constexpr (std::is_const_v<C>) {
        return read_at(c, i, where);
    } else {
        using E = element_t<C>;
        const std::size_t k = slot(c, i, where);
        if constexpr (is_order_tracked<C>::value) c.touch();
        return reinterpret_cast<E*>(raw_base(c).data())[k];
    }
}

template <typename C, typename N>
WALNUT_FORCE_INLINE bool covers(const C& c, const N& n) noexcept {
    const std::size_t size = raw_base(c).size();
    if constexpr (std::is_integral_v<N>) {
        if constexpr (std::is_signed_v<N>) {
            if (n <= 0) return true;
        }
        return static_cast<std::size_t>(n) <= size;
    } else {
        if (n.is_special()) return false;
        if (n.is_negative()) return true;
        return !static_cast<bool>(N(static_cast<unsigned long long>(size)) < n);
    }
}

template <typename C, typename I>
WALNUT_FORCE_INLINE auto& write_at_touched(C& c, const I& i, const safety::site& where = safety::site{}) noexcept {
#if defined(WALNUT_CHECK_PARALLEL)
    return write_at(c, i, where);
#else
    if constexpr (std::is_const_v<C>) {
        return read_at(c, i, where);
    } else {
        using E = element_t<C>;
        const std::size_t k = slot(c, i, where);
        return reinterpret_cast<E*>(raw_base(c).data())[k];
    }
#endif
}

template <typename C>
inline std::int64_t hardware_size(const C& c) { return static_cast<std::int64_t>(c.size()); }

template <typename C>
inline auto begin(C& c) { return coll::data(c); }

template <typename C>
inline auto end(C& c) { return coll::data(c) + c.size(); }

template <typename T>
inline vector<T> from_items(std::vector<T> items) {
    if constexpr (std::is_same_v<T, bool>) return vector<T>(items.begin(), items.end());
    else return items;
}

template <typename... T>
struct ttag {};

template <typename C, typename... A>
inline element_t<C>& emplace_back(C& c, A&&... args) {
    using E = element_t<C>;
    if constexpr (std::is_same_v<E, bool>) {
        c.push_back(bool(std::forward<A>(args)...));
    } else if constexpr (std::is_constructible_v<E, A&&...>) {
        c.emplace_back(std::forward<A>(args)...);
    } else {
        c.emplace_back(E{std::forward<A>(args)...});
    }
    return coll::data(c)[c.size() - 1];
}

template <typename C>
inline element_t<C> take_back(C& c) {
    auto& raw = coll::untracked(c);
    element_t<C> out = std::move(coll::data(raw)[raw.size() - 1]);
    raw.pop_back();
    return out;
}

template <typename C, typename V>
inline void insert_at(C& c, long long index, const V& value) {
    c.insert(c.begin() + index, value);
}

template <typename C>
inline element_t<C> erase_at(C& c, long long index) {
    auto& raw = coll::untracked(c);
    element_t<C> out = std::move(coll::data(raw)[index]);
    raw.erase(raw.begin() + index);
    return out;
}

template <typename C>
inline void truncate(C& c, long long count) {
    auto& raw = coll::untracked(c);
    raw.erase(raw.begin() + count, raw.end());
}

template <typename C>
inline void append(C& c, const C& other) {
    if (&c == &other) {
        const C copy = other;
        c.insert(c.end(), copy.begin(), copy.end());
        return;
    }
    c.insert(c.end(), other.begin(), other.end());
}

template <typename C>
inline void reverse(C& c) {
    const u32 before = coll::order_bits(c);
    auto& raw = coll::untracked(c);
    std::reverse(coll::data(raw), coll::data(raw) + raw.size());
    const long long b = to_ll(before);
    coll::remember_order(c, u32(static_cast<unsigned long long>(((b & order_ascending) << 1) | ((b & order_descending) >> 1))));
}

template <typename C>
inline void sort(C& c) {
    auto& raw = coll::untracked(c);
    using E = std::remove_reference_t<decltype(*coll::data(raw))>;
    std::stable_sort(coll::data(raw), coll::data(raw) + raw.size(), [](const E& a, const E& b) { return sorting::ordered_less(a, b); });
    coll::remember_order(c, u32(static_cast<unsigned long long>(order_ascending)));
}

template <typename C>
inline void sort_unstable(C& c) {
    auto& raw = coll::untracked(c);
    using E = std::remove_reference_t<decltype(*coll::data(raw))>;
    std::sort(coll::data(raw), coll::data(raw) + raw.size(), [](const E& a, const E& b) { return sorting::ordered_less(a, b); });
    coll::remember_order(c, u32(static_cast<unsigned long long>(order_ascending)));
}

template <typename C>
inline void resize_fill(C& c, long long count, const element_t<C>& value) {
    c.resize(static_cast<std::size_t>(count), value);
}

} // namespace coll
} // namespace walnut_rt

#endif // WALNUT_COLLECTIONS_HPP
