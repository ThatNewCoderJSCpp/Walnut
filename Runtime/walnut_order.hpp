#ifndef WALNUT_ORDER_HPP
#define WALNUT_ORDER_HPP

#include "walnut_runtime.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace walnut_rt {
namespace sorting {
namespace detail {

enum coarse_class : std::uint8_t {
    coarse_neg_inf       = 0,
    coarse_finite        = 1,
    coarse_pos_inf       = 2,
    coarse_nan           = 3,
    coarse_undefined     = 4,
    coarse_indeterminate = 5
};

template <typename T> struct is_wint : std::false_type {};
template <std::size_t B, mp::sign S> struct is_wint<wint<B, S>> : std::true_type {};

template <typename T> struct wint_bits { static constexpr std::size_t value = 0; };
template <std::size_t B, mp::sign S> struct wint_bits<wint<B, S>> { static constexpr std::size_t value = B; };

template <typename T> struct is_signed_floatmp : std::false_type {};
template <std::size_t TB, std::size_t MB> struct is_signed_floatmp<mp::floatmp<TB, MB, mp::sign::is_signed>> : std::true_type {};

template <typename T> struct is_unsigned_floatmp : std::false_type {};
template <std::size_t TB, std::size_t MB> struct is_unsigned_floatmp<mp::floatmp<TB, MB, mp::sign::is_unsigned>> : std::true_type {};

template <typename T> struct floatmp_bits { static constexpr std::size_t value = 0; };
template <std::size_t TB, std::size_t MB, mp::sign S> struct floatmp_bits<mp::floatmp<TB, MB, S>> { static constexpr std::size_t value = TB; };

template <typename T, typename = void>
struct has_special_api : std::false_type {};

template <typename T>
struct has_special_api<T, std::void_t<
    decltype(static_cast<bool>(std::declval<const T&>().is_nan())),
    decltype(static_cast<bool>(std::declval<const T&>().is_undefined())),
    decltype(static_cast<bool>(std::declval<const T&>().is_indeterminate())),
    decltype(static_cast<bool>(std::declval<const T&>().is_infinite()))>> : std::true_type {};

template <typename T, typename = void>
struct has_is_negative : std::false_type {};

template <typename T>
struct has_is_negative<T, std::void_t<decltype(static_cast<bool>(std::declval<const T&>().is_negative()))>> : std::true_type {};

template <typename T>
inline constexpr bool is_plain_int_v = std::is_integral_v<T> && !std::is_same_v<T, bool>;

template <typename T>
inline constexpr bool has_total_order_v = is_wint<T>::value || has_special_api<T>::value || std::is_floating_point_v<T>;

template <typename T>
inline std::uint8_t coarse_class_of(const T& x) noexcept {
    if constexpr (is_wint<T>::value) {
        switch (x.kind()) {
            case special_kind::neg_inf:       return coarse_neg_inf;
            case special_kind::pos_inf:       return coarse_pos_inf;
            case special_kind::nan:           return coarse_nan;
            case special_kind::undefined:     return coarse_undefined;
            case special_kind::indeterminate: return coarse_indeterminate;
            default:                          return coarse_finite;
        }
    } else if constexpr (has_special_api<T>::value) {
        if (x.is_nan()) return coarse_nan;
        if (x.is_undefined()) return coarse_undefined;
        if (x.is_indeterminate()) return coarse_indeterminate;
        if (x.is_infinite()) {
            if constexpr (has_is_negative<T>::value) return x.is_negative() ? coarse_neg_inf : coarse_pos_inf;
            else return coarse_pos_inf;
        }
        return coarse_finite;
    } else {
        if (std::isnan(x)) return coarse_nan;
        if (std::isinf(x)) return x < 0 ? coarse_neg_inf : coarse_pos_inf;
        return coarse_finite;
    }
}

template <typename T>
inline bool total_less(const T& a, const T& b) {
    if constexpr (is_wint<T>::value) {
        if (a.kind() == special_kind::none && b.kind() == special_kind::none) return a < b;
    }
    if constexpr (has_total_order_v<T>) {
        const std::uint8_t ca = coarse_class_of(a);
        const std::uint8_t cb = coarse_class_of(b);
        if (ca != cb) return ca < cb;
        return ca == coarse_finite && static_cast<bool>(a < b);
    } else {
        return static_cast<bool>(a < b);
    }
}

inline constexpr std::uint8_t descending_coarse(std::uint8_t c) noexcept {
    return c <= coarse_pos_inf ? static_cast<std::uint8_t>(coarse_pos_inf - c) : c;
}

template <typename T>
inline bool total_greater(const T& a, const T& b) {
    if constexpr (is_wint<T>::value) {
        if (a.kind() == special_kind::none && b.kind() == special_kind::none) return b < a;
    }
    if constexpr (has_total_order_v<T>) {
        const std::uint8_t ca = descending_coarse(coarse_class_of(a));
        const std::uint8_t cb = descending_coarse(coarse_class_of(b));
        if (ca != cb) return ca < cb;
        return ca == coarse_finite && static_cast<bool>(b < a);
    } else {
        return static_cast<bool>(b < a);
    }
}

}  // namespace detail

template <typename T>
inline bool ordered_less(const T& a, const T& b) {
    return detail::total_less(a, b);
}

template <typename T>
inline bool ordered_greater(const T& a, const T& b) {
    return detail::total_greater(a, b);
}

}  // namespace sorting
}  // namespace walnut_rt

#endif  // WALNUT_ORDER_HPP
