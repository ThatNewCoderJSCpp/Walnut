#ifndef WALNUT_FIZMO_ARRAYS_HPP
#define WALNUT_FIZMO_ARRAYS_HPP

#include "walnut_collections.hpp"
#include "walnut_parallel.hpp"
#include "fizmo/../../Source/Arrays/dynamic_array/dynamic_array.hpp"
#include "fizmo/../../Source/Arrays/small_vector/small_vector.hpp"

namespace walnut_rt {
namespace coll {

template <typename T>
using dynamic_array = order_tracked<fizmo::collections::DynamicArray<T>>;

template <typename T, std::size_t N = 0>
using small_vector = order_tracked<fizmo::collections::SmallVector<T, N == 0 ? fizmo::default_inline_capacity<T>::value : N>>;

template <typename N>
inline std::size_t sz(const N& n) { return order_detail::as_size(n); }

template <typename C, typename N>
inline void ensure_capacity(C& c, const N& n) { (void)c.ensure_capacity(sz(n)); }

template <typename C>
inline void shrink(C& c) { (void)c.shrink(); }

template <typename C>
inline void deallocate(C& c) { c.deallocate(); }

template <typename C, typename N>
inline void resize_uninit(C& c, const N& n) { (void)c.resize_uninit(sz(n)); }

template <typename C, typename N>
inline C pop_back_count(C& c, const N& n) { return C(c.pop_back_count(sz(n))); }

template <typename C, typename N>
inline C pop_front_count(C& c, const N& n) { return C(c.pop_front_count(sz(n))); }

template <typename C, typename A, typename B>
inline C pop_unordered_range(C& c, const A& start, const B& stop) { return C(c.pop_unordered(sz(start), sz(stop))); }

template <typename C, typename A, typename B, typename D>
inline void copy_within(C& c, const A& src, const B& count, const D& dst) { c.copy_within(sz(src), sz(count), sz(dst)); }

template <typename C, typename A, typename B, typename D>
inline void move_within(C& c, const A& src, const B& count, const D& dst) { c.move_within(sz(src), sz(count), sz(dst)); }

template <typename C, typename A, typename B, typename D>
inline void swap_ranges(C& c, const A& a, const B& b, const D& count) { c.swap_ranges(sz(a), sz(b), sz(count)); }

template <typename C, typename I, typename... A>
inline element_t<C>& emplace_at(C& c, const I& index, A&&... args) {
    using E = element_t<C>;
    if constexpr (std::is_constructible_v<E, A&&...>) return c.emplace(sz(index), std::forward<A>(args)...);
    else return c.emplace(sz(index), E{std::forward<A>(args)...});
}

template <typename C, typename A, typename B>
inline void take_range(C& c, C& src, const A& start, const B& stop) {
    src.guard_structure("elements were moved out of it");
    c.take_range(static_cast<typename C::base_type&>(src), sz(start), sz(stop));
}

}  // namespace coll
}  // namespace walnut_rt

namespace fizmo {

template <typename Base>
struct is_trivially_relocatable<walnut_rt::coll::order_tracked<Base>> : is_trivially_relocatable<Base> {};

template <std::size_t B, fizmo::multiprecision::sign S>
struct is_zero_initializable<walnut_rt::wint<B, S>> : std::true_type {};

}  // namespace fizmo

#endif // WALNUT_FIZMO_ARRAYS_HPP
