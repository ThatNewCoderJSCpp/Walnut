# core

`core` holds the parts of the library that almost every program needs. Every Walnut program gets it automatically: there is nothing to `import`, and its names are always available. It has `std::move` and `std::forward`, `std::core` (`to_string` and checks on number values such as `is_integer`, `is_even` and `is_finite`), `std::traits` (type traits and type operations), `std::concepts` (ready-made concepts), and directly in `std` the function types (`std::Predicate`, `std::Compare` and the rest) with ready-made comparators, the constant types (`std::true_type`, `std::bool_constant` and the rest), `std::enable_if` and `std::initializer_list`.

## Contents

1. [std::move](#stdmove)
2. [std::forward](#stdforward)
3. [std::core::to_string](#stdcoreto_string)
4. [Checking numbers](#checking-numbers)
5. [std::traits](#stdtraits)
6. [std::concepts](#stdconcepts)
7. [Constants](#constants)
8. [enable_if](#enable_if)
9. [std::initializer_list](#stdinitializer_list)
10. [Function types and comparators](#function-types-and-comparators)
11. [Hardware numbers](#hardware-numbers)
12. [in, not in and match](#in-not-in-and-match)
13. [std::Flags](#stdflags)
14. [Errors](#errors)

## std::move

```walnut
template <typename T>
constexpr function move(T&: value) noexcept -> T&&;

template <typename T>
constexpr function move(T&&: value) noexcept -> T&&;
```

`std::move(x)` lets `x` be moved from: it gives `x` back as an rvalue reference (`T&&`), so a move constructor or move assignment is chosen instead of a copy. It doesn't move anything itself; the move happens when the result is used to construct or assign another object. `std::core::move` is the same function under its older name, so code that uses it keeps working.

```walnut
class Track {
public:
    int: size;
    constructor(int: n) : size = n { }
    constructor(const Track&: other) : size = other.size { }
    constructor(Track&&: other) : size = other.size {
        other.size = 0;
    }
} end class Track

function main() -> int {
    Track: a = Track(8);
    Track: b = a;
    Track: c = std::move(b);
    return 0;
} end function main
```

Here `a.size` and `c.size` are `8`, and `b.size` is `0`: `b` was copied from `a`, then `c` was moved from `b`.

- After a move, the moved-from object is still valid, but its value is whatever the move constructor or move assignment left in it.
- `std::move` on a temporary is allowed and has no extra effect.
- `std::move(x)` does the same thing as `static_cast<T&&>(x)`.
- It is `constexpr`, so it can be used in constant expressions, and `noexcept`, so it can be used in `noexcept` functions and destructors.
- Because it is in `std::core`, a function of your own called `move` doesn't clash with it.

```walnut
constexpr function shifted(int: n) -> int {
    int: copy = std::move(n);
    return copy + 6;
} end function shifted

static_assert(shifted(4) == 10, "shifted adds 6");

function main() -> int {
    constexpr int: seven = std::move(7);
    return 0;
} end function main
```

Here `seven` is `7`.

## std::forward

```walnut
template <typename T>
constexpr function forward(std::traits::discard_ref<T>&: value) noexcept -> T&&;
template <typename T>
constexpr function forward(std::traits::discard_ref<T>&&: value) noexcept -> T&&;
```

`std::forward<T>(x)` passes on a [forwarding reference](../../documentation.md#copying-and-moving) the way it arrived: when the caller gave a variable, `T` is a reference and `forward` gives an lvalue, and when the caller gave a temporary, `forward` gives an rvalue so the value can be moved. `T` is always written out, because it is the template parameter of the function doing the forwarding. `std::core::forward` is the same function under its older name.

```walnut
function take(int&: x) -> string {
    return "kept";
} end function take

function take(int&&: x) -> string {
    return "moved";
} end function take

template <typename T>
function relay(T&&: value) -> string {
    return take(std::forward<T>(value));
} end function relay

function main() -> int {
    int: n = 3;
    string: a = relay(n);
    string: b = relay(4);
    string: c = relay(std::move(n));
    return 0;
} end function main
```

Here `a` is `"kept"`, and `b` and `c` are `"moved"`.

- It does the same thing as `static_cast<T&&>(x)`.
- With a pack, forward each element: `make(std::forward<Ts>(args)...)`.
- It is mostly used in [template constructors](../../documentation.md#constructors-and-destructors) and wrapper functions that hand their arguments to something else.

## std::core::to_string

```walnut
template <typename T>
function to_string(const T&: value) -> string;
```

`std::core::to_string(x)` turns a value into a `string`:

- a class with a `to_string()` method gives what that method returns (a `string` or a `text`), and one with a `stringify()` method instead uses that. It's a [hook](../../documentation.md#hooks), so a `to_string` overload of your own for your type, written inside `namespace std::core { ... }`, is used before either;
- a number, `bool`, `char`, `string` or `text` gives the same text a template string `${x}` would: `true`, `42`, `2.5`.

```walnut
class Point {
public:
    int: x = 0;
    int: y = 0;
    function to_string() const -> string {
        return "(" + std::core::to_string(x) + ", " + std::core::to_string(y) + ")";
    } end function to_string
} end class Point

function main() -> int {
    Point: p;
    p.x = 3;
    string: a = std::core::to_string(p);
    string: b = std::core::to_string(2.5);
    string: c = std::core::to_string(true);
    return 0;
} end function main
```

Here `a` is `"(3, 0)"`, `b` is `"2.5"` and `c` is `"true"`.

- A class without a `to_string()` method is an error, because there is nothing to call.
- [`std::concepts::has_to_string<T>`](#stdconcepts) is the concept it checks, so your own templates can require it: `template <std::concepts::has_to_string T>`.
- `std::io` uses the same check to print classes, so a class with `to_string()` works with `println` and `<<`. See [io](io.md#your-own-types).

## Checking numbers

These functions in `std::core` check a number's value. They take any built-in integer or float type (not `bool` or `char`), and almost all of them are `constexpr`, so they work in `static_assert`, `if constexpr` and other constants as well as while the program runs. Unlike [the traits](#stdtraits), which describe types, these look at the value they're given.

```walnut
import module.io

using namespace std::core;

function main() -> int {
    static_assert(is_integer(5) && is_integer(4.0) && !is_integer(4.5), "whole numbers");
    static_assert(is_even(10) && is_odd(-3) && is_even(6.0) && !is_odd(2.5), "parity");
    float: ratio = 0.0;
    ratio = ratio / 0.0;
    std::io::println(is_finite(ratio), " ", is_indeterminate(ratio), " ", is_power_of_two(64), " ", is_between(7, 1, 10));
    return 0;
} end function main
```

This prints `0 1 1 1`.

| Function | True when `x` |
|---|---|
| `is_integer(x)` | Is a whole number. For an integer type, true unless it holds a special value; for a float, true when it is finite and has no fractional part (`3.0`, `-12.0`, `1.0e40`) |
| `is_even(x)`, `is_odd(x)` | Is a whole number that is even or odd. A float with a fractional part is neither |
| `is_zero(x)`, `is_nonzero(x)` | Is `0`, or is a number other than `0` |
| `is_positive(x)`, `is_negative(x)` | Is above or below `0`. `inf` is positive and `-inf` negative |
| `is_nonnegative(x)`, `is_nonpositive(x)` | Is `0` or above, or `0` or below |
| `is_finite(x)` | Is an ordinary number, not one of the [special values](../../documentation.md#special-values) |
| `is_infinite(x)` | Is `inf` or `-inf` |
| `is_nan(x)`, `is_undefined(x)`, `is_indeterminate(x)` | Is that special value |
| `is_special(x)` | Is any special value |
| `is_power_of_two(x)` | Is a positive power of two: `1`, `2`, `4`, ... and, for floats, `0.5`, `0.25`, ... |
| `is_multiple_of(x, n)` | Is `n` times a whole number. `n` can't be `0` |
| `is_between(x, low, high)` | Is from `low` to `high`, both included |
| `is_normal(x)`, `is_subnormal(x)` | For floats only: is a nonzero finite value at or above `float_traits<T>::min()`, or a nonzero value below it. These two run only while the program runs, not at compile time |

- A special value is never a whole number, even, odd, zero or nonzero, and `nan`, `undefined` and `indeterminate` are neither positive nor negative.
- `x is inf`, `x is nan`, `x is undefined` and `x is indeterminate` also work in constants now, so they can be used in `constexpr` functions and `static_assert`.

## std::traits

Type traits answer questions about types while compiling. Each one is a `constexpr` [variable template](../../documentation.md#variable-templates), so `std::traits::is_integer<T>` is a `bool` constant that works in `static_assert`, `if constexpr`, `requires` clauses and concepts.

```walnut
template <typename T>
function describe(T: value) -> string {
    if constexpr (std::traits::is_integer<T>) then {
        return "an integer";
    } else if constexpr (std::traits::is_floating<T>) then {
        return "a float";
    } else then {
        return "something else";
    }
} end function describe

function main() -> int {
    static_assert(std::traits::is_same<int, int>, "same type");
    static_assert(!std::traits::is_pointer<int>, "not a pointer");
    static_assert(std::traits::integer_rank<long int> > std::traits::integer_rank<int>, "long int is wider");
    string: a = describe(3);
    string: b = describe(2.5);
    string: c = describe("x");
    return 0;
} end function main
```

Here `a` is `"an integer"`, `b` is `"a float"` and `c` is `"something else"`.

Every `bool` trait comes in two parts: the value `std::traits::is_integer<T>` that you use, and a struct `std::traits::extend::is_integer<T>` behind it whose `value` it reads. The struct is there so you can [extend a trait](#extending-a-trait) to your own types. The traits made from other traits, such as `is_number`, read those values, so extending `is_integer` also changes `is_number`, `is_scalar` and the rest.

**Kinds of value**

| Trait | `true` when `T` is |
|---|---|
| `is_integer<T>` | An integer type: `int`, `long int`, `unsigned short int` and the rest. Never `bool` or `char` |
| `is_signed_integer<T>`, `is_unsigned_integer<T>` | A signed or an unsigned integer type |
| `is_float<T>` (`is_floating<T>`) | A float type: `float`, `short float`, `unsigned long float` and the rest |
| `is_signed_float<T>`, `is_unsigned_float<T>` | A signed or an unsigned float type |
| `is_hardware<T>` | One of the [hardware numbers](#hardware-numbers), such as `std::hardware_float` or `std::hardware_int32`, which are C++'s own `float`, `int32_t` and so on |
| `is_hardware_int<T>` | One of the hardware integers, `std::hardware_int8` to `std::hardware_uint64` |
| `is_hardware_float<T>` | `std::hardware_float` or `std::hardware_double` |
| `is_number<T>` (`is_arithmetic<T>`) | An integer or float type |
| `is_signed<T>`, `is_unsigned<T>` | A signed or an unsigned number type |
| `is_bool<T>` (`is_boolean<T>`) | `bool` |
| `is_char<T>` (`is_character<T>`) | `char` |
| `is_string<T>`, `is_text<T>` | Only `string`, or only `text`; write `is_string<T> \|\| is_text<T>` for either |
| `is_text_like<T>` | `string`, `text` or `char` |
| `is_enum<T>` | An enum |
| `is_void<T>` | `void` |
| `is_dynamic<T>` | `var` |
| `is_special<T>` | A [special value](../../documentation.md#special-values) type such as `undefined` |
| `is_null_pointer<T>` | The type of `nullptr` |
| `is_scalar<T>` | A number, `bool`, `char`, enum, pointer or `nullptr` |
| `is_fundamental<T>` | A scalar, `void`, a string type or `var` |
| `is_compound<T>` | Not fundamental: an array, class, function, reference and so on |

**Kinds of type**

| Trait | `true` when `T` is |
|---|---|
| `is_const<T>`, `is_volatile<T>` | `const` or `volatile` |
| `is_ref<T>` (`is_reference<T>`), `is_lvalue_ref<T>`, `is_rvalue_ref<T>` | A reference (`T&` or `T&&`), only `T&`, only `T&&` |
| `is_pointer<T>` | A pointer |
| `is_array<T>`, `is_fixed_array<T>`, `is_runtime_array<T>` | An array, one with a size known while compiling, or one whose size is only known while running |
| `is_function<T>`, `is_closure<T>`, `is_callable_type<T>` | A function type, a lambda's type, or either |
| `is_class<T>` (`is_record<T>`), `is_struct<T>`, `is_union<T>` | A class, struct or union (`is_class` is all three), only a `struct`, only a `union` |
| `is_variant<T>` | A `variant(...)` |
| `is_native<T>` | A [C++ class](../../documentation.md#using-c-classes) used from Walnut |
| `is_abstract<T>` | A class with a method that has no body (`abstract`, or `virtual` without a body) |
| `is_polymorphic<T>` | A class with a virtual method or destructor, of its own or inherited |
| `is_empty<T>` | A class with no fields (of its own or inherited) and no virtual methods |
| `is_object<T>` | Not a reference, function or `void` |

**What a type can do**

| Trait | `true` when `T` |
|---|---|
| `is_default_constructible<T>` | Can be made with no arguments |
| `is_copy_constructible<T>`, `is_move_constructible<T>` | Can be copied, or moved, into a new object |
| `is_copy_assignable<T>`, `is_move_assignable<T>` | Can be copied, or moved, into an existing object |
| `is_copyable<T>`, `is_movable<T>` | Both of the above |
| `is_constructible<T, Args...>` | Can be made from values of the types `Args` (none means with no arguments), the way `T(args...)` would. A type like `int&` stands for a variable, `int` or `int&&` for a temporary |
| `is_nothrow_constructible<T, Args...>` | Can be made that way without throwing: the constructor it picks is `noexcept` or can't throw, the same answer `noexcept(T(args...))` gives. For a constructor Walnut writes itself, every base and field has to be made without throwing too |
| `is_constexpr_constructible<T, Args...>` | Can be made that way while compiling: the constructor it picks is `constexpr` (or `consteval`), or Walnut writes it and every base and field qualifies, with constant initializers. Built-in numbers, `bool`, `char`, strings, enums and pointers always can; `var`, variants and lambdas can't |
| `is_nothrow_default_constructible<T>`, `is_nothrow_copy_constructible<T>`, `is_nothrow_move_constructible<T>` | `is_nothrow_constructible` with no arguments, a `const T&` or a `T&&` |
| `is_constexpr_default_constructible<T>`, `is_constexpr_copy_constructible<T>`, `is_constexpr_move_constructible<T>` | The same for `is_constexpr_constructible` |
| `is_assignable<T, U>` | A `T` variable can be given a `U` with `=`: `T` isn't `const`, and the value converts, or `T` has an `operator(=)` that takes it, or `U` is a `T` and every field can be assigned (no `const` or reference fields) |
| `is_nothrow_assignable<T, U>`, `is_constexpr_assignable<T, U>` | That assignment can't throw, or is `constexpr` |
| `is_nothrow_copy_assignable<T>`, `is_nothrow_move_assignable<T>`, `is_constexpr_copy_assignable<T>`, `is_constexpr_move_assignable<T>` | The same with a `const T&` or a `T&&` |
| `is_destructible<T>` | Can be destroyed: not `void` or a function type, and no `destructor() = delete` of its own or in a base |
| `is_nothrow_destructible<T>` | The same as `is_destructible`, since destructors are always `noexcept` |
| `is_equality_comparable<T>` | Has `==` and `!=` |
| `is_totally_ordered<T>` | Has `==`, `!=`, `<`, `>`, `<=` and `>=` |
| `is_iterable<T>` | Has `begin()` and `end()` |
| `is_iterator<T>`, `is_random_access_iterator<T>` | Is an iterator, or one that can jump (see [std::concepts](#stdconcepts)) |
| `has_to_string<T>` | Has a `to_string()` or `stringify()` method |
| `is_stringifiable<T>` | Can be turned into a string with [`std::core::to_string`](#stdcoreto_string): a number, `bool`, `char`, `string`, `text`, enum or `var`, or a class with `to_string()` |
| `is_hashable<T>` | Has a `hash()` or `hash_code()` method |
| `can_for_each<T>` | Works in a for-each loop, checked the same way the compiler checks the loop itself (see below) |
| `is_container<T>` | A fixed-size array, or a class that works in a for-each loop and has `size()`, like `Vector`, `Map` or `Set`. `string` and `text` aren't counted, so code that treats containers and text differently can tell them apart |
| `is_callable<F, Args...>` | A value of type `F` can be called with values of the types `Args`, as in `f(args...)` (see below) |
| `is_function_like<F>` | A function, a pointer to one, a lambda, or a class with an `operator(())`, whatever its parameters |
| `has_operator<Op, A, B>`, `overloads_operator<Op, A, B>` | The operator `Op` works on those types, or works through an operator function someone wrote (see below) |

**Comparing types**

| Trait | `true` when |
|---|---|
| `is_same<A, B>` | `A` and `B` are the same type |
| `is_same_ignoring_cv<A, B>`, `is_same_decayed<A, B>` | They are the same once `const` and `volatile` are removed, or once both are [decayed](#type-operations) |
| `is_convertible<From, To>` | A `From` converts to a `To` without a cast (for a value, `value can To` asks whether it converts with or without a cast; see [is, as and can](../../documentation.md#checking-types-with-is-as-and-can)) |
| `is_base_of<Base, Derived>`, `is_derived_from<Derived, Base>` | `Base` is `Derived` or one of its base classes |

**Numbers about types.** These are `int`s, not `bool`s:

| Trait | Is |
|---|---|
| `integer_bits<T>`, `float_bits<T>` | How many bits an integer or float type has |
| `integer_digits10<T>` | How many decimal digits an integer type always holds, the same as `integer_traits<T>::digits10` |
| `float_mantissa_bits<T>`, `float_exponent_bits<T>` | How the bits of a float type are split |
| `float_digits10<T>`, `float_max_digits10<T>`, `float_exponent_bias<T>`, `float_max_exponent<T>`, `float_min_exponent<T>`, `float_max_exponent10<T>`, `float_min_exponent10<T>` | A float type's decimal precision and exponent range, the same as in [float_traits](#integer_traits-float_traits-and-numeric_traits) |
| `float_epsilon<T>`, `float_min<T>`, `float_max<T>`, `float_lowest<T>`, `float_subnormal_min<T>` | Not `int`s but values of the float type `T` itself: the same as `float_traits<T>::epsilon()` and the others, worked out while compiling |
| `integer_rank<T>`, `float_rank<T>` | The width step of an integer or float type, as an `unsigned int`. The narrowest type is `0` (`short short int`, `short short float`) and each wider one adds one, so `int` and `float` are both `2` and `long int` is `3` |
| `array_extent<T>` | The number of elements of a fixed-size array type |
| `enum_min<E>`, `enum_max<E>` | The smallest and largest value of an enum's enumerators, in the enum's underlying type |
| `enum_bits<E>` | Each enumerator's value used as a bit position and put together, so `enum P { A, B, D = 3 }` gives `0b1011`, which is `11`. It's an `unsigned long long integer` (2048 bits), so every enumerator has to be below 2048 |

See [Traits](../../documentation.md#traits) for details, and [Extending traits for your types](../../documentation.md#extending-traits-for-your-types) for an overview of changing the answers for a type of your own.

### Checking what a type can do

These traits ask the compiler to try a piece of code quietly and report whether it would compile, so they answer exactly what using the type would do, including overloads, templates, conversions and `const`.

**Calling.** `is_callable<F, Args...>` is `true` when `f(args...)` would work for an `F` called `f` and arguments of the types `Args`; with no `Args` it asks about `f()`. `F` has to be something that can be called in the first place (`is_function_like<F>`), so an `int` is never callable, even though `x(5)` can mean something else for one. Use it to make sure a `typename Fn` really is a function that takes what you'll pass it:

```walnut
template <typename Fn>
requires std::traits::is_callable<Fn, int>
function apply(Fn: f, int: x) -> int {
    return f(x);
} end function apply
```

`apply([](int: x) -> int { return x + 1; }, 4)` and `apply(twice, 4)` work; `apply(3, 4)` is an error naming the requirement. `is_function` is narrower: it's only `true` for a function *type*, not for lambdas, pointers to functions or classes with `operator(())`.

**For-each loops.** `can_for_each<T>` runs the same check as `for (x : items)`: arrays, `string`, `text`, `string_view`, generators and `var` always work; a class needs `begin()` and `end()`, the value `begin()` gives has to work with `!=` against what `end()` gives, with `++` and with `*`. `is_iterable<T>` only checks that `begin()` and `end()` exist, so a class whose `begin()` returns an `int` is iterable but can't be looped over.

**Operators.** `has_operator<Op, A, B>` is `true` when the operator works with an `A` on the left and a `B` on the right, whether it's built in or an operator function; `B` can be left out to mean `A` again, and the unary ones take just `A`. `overloads_operator<Op, A, B>` is only `true` when the operator works and the operator used is a function someone wrote, in a class or outside one. `Op` is one of the tag types in `std::traits::op`:

| Group | Tags |
|---|---|
| Arithmetic | `add`, `subtract`, `multiply`, `divide`, `modulo`, `power` |
| Comparison | `equal`, `not_equal`, `less`, `greater`, `less_equal`, `greater_equal` |
| Logic and bits | `logical_and`, `logical_or`, `bit_and`, `bit_or`, `bit_xor`, `shift_left`, `shift_right` |
| Assignment | `assign`, `add_assign`, `subtract_assign`, `multiply_assign`, `divide_assign`, `modulo_assign`, `power_assign`, `bit_and_assign`, `bit_or_assign`, `bit_xor_assign`, `shift_left_assign`, `shift_right_assign` |
| One operand | `negate` (`-x`), `positive` (`+x`), `logical_not` (`!x`), `bit_not` (`~x`), `increment` (`++x`), `decrement` (`--x`), `dereference` (`*x`) |
| Others | `subscript` (`a[b]`), `call` (`f(args...)`, taking any number of argument types) |

```walnut
using namespace std::traits;
static_assert(has_operator<op::add, int, float>, "int + float");
static_assert(has_operator<op::add, Money> && overloads_operator<op::add, Money>, "Money has its own +");
static_assert(!has_operator<op::less, Point>, "Points can't be ordered");
static_assert(has_operator<op::subscript, std::collections::Vector<int>, long int>, "v[i]");
static_assert(has_operator<op::dereference, int*> && !has_operator<op::dereference, int>, "*p");
```

A type written as a reference stands for a variable (`int&`), and one without for a value. Any type converts to `var`, so the operators of `var` would make every operator look available; an operator that only works by turning a non-`var` operand into a `var` doesn't count. The [io](io.md#your-own-types) module adds `has_ostream_operator`, `has_istream_operator` and `is_printable` on top of these.

### Extending a trait

To make a trait `true` for a type of your own, specialize its struct in `std::traits::extend` and inherit from `std::true_type` (or `std::false_type` to turn it off):

```walnut
class Money {
public:
    long int: cents = 0;
} end class Money

namespace std {
    namespace traits {
        namespace extend {
            template <>
            struct is_integer<Money> inherits std::true_type {
            } end struct is_integer
        } end namespace extend
    } end namespace traits
} end namespace std

template <typename T>
requires std::traits::is_number<T>
function needs_number(const T&: x) -> bool {
    return true;
} end function needs_number

function main() -> int {
    bool: whole = std::traits::is_integer<Money>;
    bool: number = std::traits::is_number<Money>;
    bool: ok = needs_number(Money());
    return 0;
} end function main
```

Here `whole`, `number` and `ok` are all `true`: `is_number` is built from `is_integer`, so it follows. A partial specialization works the same way, as in `template <typename T> struct is_integer<Wrapper<T>> inherits std::true_type { }`. The [math](math.md) library uses this to make `is_float` true for `BigFloat`.

The number traits and type operations extend the same way, with a struct in `std::traits::extend` of the same name. A number trait's struct has a `value`, and a type operation's struct has a `type`:

```walnut
class Half {
public:
    unsigned short int: raw = 0;
} end class Half

namespace std {
    namespace traits {
        namespace extend {
            template <>
            struct is_float<Half> inherits std::true_type {
            } end struct is_float

            template <>
            struct float_bits<Half> {
                static constexpr unsigned int: value = 16;
            } end struct float_bits

            template <>
            struct make_unsigned<Half> {
                using type = unsigned short int;
            } end struct make_unsigned

            template <>
            struct common_type<Half, int> {
                using type = Half;
            } end struct common_type
        } end namespace extend
    } end namespace traits
} end namespace std

function main() -> int {
    static_assert(std::traits::float_bits<Half> == 16, "16 bits");
    static_assert(std::traits::is_same<std::traits::make_unsigned<Half>, unsigned short int>, "its unsigned type");
    static_assert(std::traits::is_same<std::traits::common_type<Half, int>, Half>, "Half and int meet at Half");
    return 0;
} end function main
```

- The number traits with a struct are `integer_rank`, `float_rank`, `integer_bits`, `integer_digits10`, `float_bits`, `float_mantissa_bits`, `float_exponent_bits`, `float_digits10`, `float_max_digits10`, `float_exponent_bias`, `float_max_exponent`, `float_min_exponent`, `float_max_exponent10`, `float_min_exponent10`, `array_extent`, and `float_epsilon`, `float_min`, `float_max`, `float_lowest` and `float_subnormal_min`, whose `value` is a `T`.
- The type operations with a struct are `make_signed`, `make_unsigned`, `promote`, `demote`, `int_from_float`, `float_from_int`, `element_type`, `underlying_type`, `return_type` and `common_type`. `common_type` takes every type, so you specialize it for the exact list, such as `common_type<Half, int>`.
- Each struct starts out with the built-in answer. A type with no answer gets an empty struct, so the trait is a constraint error for it and `requires { std::traits::float_bits<T>; }` is `false`.
- `integer_traits<T>` and `float_traits<T>` are built from these, so a type works with them once it has every one they use: `is_integer`, `integer_bits`, `integer_rank`, `integer_digits10`, `make_signed` and `make_unsigned` for `integer_traits`, and `is_float` and every float number trait above for `float_traits`. Leaving one out is a constraint error that names it, such as `has_float_rank<Half> is not satisfied`.
- `is_hardware`, `is_builtin_integer`, `is_builtin_float` and the others that describe the compiler's own types can't be extended, and neither can the ones that try the code (`has_operator`, `is_callable`, `can_for_each`), since those follow what your type really does.

### integer_traits, float_traits and numeric_traits

`std::traits::integer_traits<T>` and `std::traits::float_traits<T>` describe a built-in integer or float type, like C++'s `std::numeric_limits` but split in two, so each only has what makes sense for its kind. Using the wrong one is an error.

```walnut
function main() -> int {
    int: biggest = std::traits::integer_traits<int>::max;
    long int: smallest = std::traits::integer_traits<long int>::min;
    int: bits = std::traits::float_traits<short float>::bits;
    int: precise = std::traits::float_traits<short float>::digits10;
    short float: eps = std::traits::float_traits<short float>::epsilon();
    static_assert(std::traits::integer_traits<unsigned short int>::max == 65535, "16 bits");
    return 0;
} end function main
```

Here `biggest` is `4294967295`, `smallest` is `-18446744073709551615`, `bits` is `64`, `precise` is `16` and `eps` is about `1.1e-16` (Walnut floats keep one more mantissa bit than IEEE `double`).

**`integer_traits<T>`**, all `static constexpr`:

| Member | Is |
|---|---|
| `bits`, `bytes` | The size in bits and bytes |
| `rank` | The same as `integer_rank<T>` |
| `is_signed` | Whether it has negative values |
| `digits`, `digits10` | How many binary digits, or whole decimal digits, it can hold without a sign |
| `radix` | `2` |
| `min`, `max`, `lowest` | The smallest and largest values (`lowest` is the same as `min`) |
| `zero`, `one` | `0` and `1` of type `T` |
| `has_special_values` | `true`: every Walnut integer can also hold [special values](../../documentation.md#special-values) |
| `is_integer`, `is_exact`, `is_bounded` | `true` |
| `type`, `signed_type`, `unsigned_type` | `T`, and its signed and unsigned forms |

**`float_traits<T>`**, all `static constexpr`; the values are functions, so they read the same way as in C++:

| Member | Is |
|---|---|
| `bits`, `bytes`, `rank` | The size in bits and bytes, and `float_rank<T>` |
| `mantissa_bits`, `exponent_bits` | How the bits are split |
| `digits`, `digits10`, `max_digits10` | Binary digits of precision (with the hidden bit), decimal digits that always survive, and decimal digits needed to write any value back exactly |
| `radix` | `2` |
| `exponent_bias`, `min_exponent`, `max_exponent`, `min_exponent10`, `max_exponent10` | The range of the exponent, in powers of 2 and of 10 |
| `is_signed`, `has_infinity`, `has_nan`, `has_subnormals`, `has_special_values` | `bool` |
| `is_integer`, `is_exact` | `false` |
| `is_bounded` | `true` |
| `epsilon()` | The gap between `1` and the next value up |
| `min()`, `max()`, `lowest()` | The smallest positive normal value, the largest value, and the most negative value (`0` for an unsigned float) |
| `subnormal_min()` | The smallest positive value |
| `infinity()`, `nan()` | Infinity and NaN |
| `round_error()` | `0.5` |

The type operations that can fail (`make_signed`, `make_unsigned`, `promote`, `demote`, `int_from_float`, `float_from_int`, `element_type`, `underlying_type`, `return_type`, `common_type`, `add_ref` and `add_rvalue_ref`) have a `requires` the same way, so using one on a type it doesn't work for is a constraint error that names it, such as `has_make_unsigned<std::hardware_double> is not satisfied`.

Each of these layout constants has a `requires`: it only exists for a type that has an answer (a built-in integer or float, or a type given one in [`std::traits::extend`](#extending-a-trait)), so `std::traits::float_bits<int>` is a constraint error at the place you wrote it, and `requires { std::traits::float_bits<T>; }` is simply `false` for such a `T`.

**Where the numbers come from.** Walnut's own floats are Fizmo's multiprecision floats, so for them `float_traits` gives what Fizmo's own `fizmo_float_traits` says: `digits10` is the whole decimal digits in `digits` binary digits (counting the hidden bit), `max_exponent` is the exponent bias and `min_exponent` is `1 - exponent_bias`, all in powers of 2 of a value written as `1.xxx`, and the values come from Fizmo's functions. The hardware floats are C++'s own `float` and `double`, so for them every member is what C++'s `std::numeric_limits` gives: `float_traits<std::hardware_float>::digits10` is `6`, `max_exponent` is `128` and `min_exponent` is `-125`. `max_exponent10` and `min_exponent10` are the largest and smallest powers of 10 that stay finite and normal for both kinds; they come from Fizmo's `fizmo_float_traits::max_exp10` and `min_exp10`, or from `std::numeric_limits` for the hardware floats. `integer_traits<T>::digits10` likewise comes from Fizmo's `max_digits_base10()` (minus one), or `std::numeric_limits` for the hardware integers.

**`numeric_traits<T>`** works for both kinds, like C++'s `std::numeric_limits`, which is handy in a template that takes either an integer or a float. It has the same names for both: the sizes (`bits`, `bytes`, `digits`, `digits10`, `max_digits10`, `radix`, the exponent ranges), the `bool`s (`is_signed`, `is_integer`, `is_exact`, `is_bounded`, `has_infinity`, `has_nan`, `has_subnormals`, `has_special_values`), and the values as functions: `max()`, `min()`, `lowest()`, `epsilon()`, `round_error()`, `subnormal_min()`, `infinity()` and `nan()`.

```walnut
import module.io

using std::traits::numeric_traits;

template <typename T>
function show_range() -> void {
    std::io::println(numeric_traits<T>::lowest(), " to ", numeric_traits<T>::max(), ", ", numeric_traits<T>::digits10, " digits");
} end function show_range

function main() -> int {
    static_assert(numeric_traits<int>::max() == 4294967295, "int max");
    show_range<short int>();
    show_range<short float>();
    return 0;
} end function main
```

This prints `-65535 to 65535, 4 digits` and `-1.797693134862316e+308 to 1.797693134862316e+308, 16 digits`.

- As in C++, `min()` is the most negative value for an integer but the smallest positive normal value for a float; use `lowest()` for the most negative value of either.
- The functions are `constexpr` for both kinds, so they work in `static_assert`, `constexpr` variables and template arguments. For an integer, `epsilon()`, `round_error()` and `subnormal_min()` are `0`, and `infinity()` and `nan()` give those special values, which Walnut integers can hold.
- Exponent members are `0` for integers, and `max_digits10` is `0`.

### Type operations

The type operations are [alias templates](../../documentation.md#alias-templates) in `std::traits`: each one names a type made from the types it's given.

```walnut
template <typename T>
function copy_of(const T&: value) -> std::traits::decay<T> {
    return value;
} end function copy_of

function main() -> int {
    std::traits::make_unsigned<int>: u = 7;
    std::traits::common_type<int, long int>: wide = 5;
    std::traits::conditional<sizeof(int) == 4, string, int>: pick = "four bytes";
    static_assert(std::traits::is_same<std::traits::discard_cv<const int>, int>, "const removed");
    int: c = copy_of(3);
    return 0;
} end function main
```

| Operation | Is |
|---|---|
| `discard_volatile<T>`, `discard_cv<T>` | `T` without `volatile`, or without `const` and `volatile` |
| `discard_ref<T>`, `discard_pointer<T>`, `decay<T>` | `T` without a reference, without a pointer, or as it would be passed by value (arrays become pointers) |
| `add_const<T>`, `add_volatile<T>`, `add_ref<T>`, `add_rvalue_ref<T>`, `add_pointer<T>` | `T` with that added |
| `make_signed<T>`, `make_unsigned<T>` | The signed or unsigned number type of the same width. Only for types that have one: C++'s own `float` and `double` (the hardware floats) have no unsigned version, so `make_unsigned` of them is a constraint error, and `requires { typename std::traits::make_unsigned<T>; }` is `false` for them |
| `promote<T>`, `demote<T>` | The next wider or narrower type of the same kind |
| `int_from_float<T>`, `float_from_int<T>` | The integer or float type of the same width |
| `element_type<T>` | The element type of an array, or `char` for strings |
| `underlying_type<E>` | The integer type behind an enum |
| `return_type<F>` | The return type of a function type |
| `common_type<Ts...>` | The type all of `Ts` convert to |
| `conditional<condition, A, B>` | `A` when the `bool` condition is true, otherwise `B`. A condition with `<` or `>` in it goes in parentheses: `conditional<(sizeof(T) > 4), A, B>` |

`discard_const(T)` is a keyword of the language rather than part of `std::traits`, like `typeof` and `decltype`.

## std::concepts

Ready-made [concepts](../../documentation.md#concepts), to use in place of `typename` or in a `requires` clause.

```walnut
template <std::concepts::integer_type T>
function half(T: x) -> T {
    return x / 2;
} end function half

template <typename T>
requires std::concepts::totally_ordered<T>
function smaller(T: a, T: b) -> T {
    return a < b ? a : b;
} end function smaller

function main() -> int {
    int: h = half(9);
    string: s = smaller("pear", "apple");
    return 0;
} end function main
```

Here `h` is `4` and `s` is `"apple"`. `half(2.5)` would be an error saying `integer_type<float> is not satisfied`.

| Concept | Satisfied when |
|---|---|
| `same_as<T, U>` | `T` and `U` are the same type |
| `same_as_ignoring_cv<T, U>` | `T` and `U` are the same once `const` and `volatile` are removed (`is_same_ignoring_cv`) |
| `same_as_decayed<T, U>` | `T` and `U` are the same once both are [decayed](#type-operations): references and `const` removed, arrays turned into pointers (`is_same_decayed`) |
| `convertible_to<From, To>` | a `From` converts to a `To` |
| `derived_from<Derived, Base>` | `Derived` is `Base` or inherits from it |
| `integer_type<T>`, `signed_integer<T>`, `unsigned_integer<T>` | `T` is an integer type (never `bool` or `char`), a signed one, an unsigned one |
| `floating_point<T>`, `real_float<T>` | `T` is a float type |
| `number<T>`, `arithmetic<T>` | `T` is an integer or float type |
| `bool_type<T>`, `char_type<T>`, `string_like<T>` | `T` is `bool`, `char`, or `string` or `text` |
| `enumeration<T>`, `class_type<T>`, `pointer<T>`, `scalar<T>` | `T` is an enum, a class, a pointer, or a [scalar](#stdtraits) |
| `default_constructible<T>`, `copy_constructible<T>`, `move_constructible<T>` | `T` can be made with no arguments, by copying, or by moving |
| `copy_assignable<T>`, `move_assignable<T>`, `copyable<T>`, `movable<T>` | `T` can be copied or moved into an existing object, or both constructed and assigned that way |
| `hashable<T>` | `T` has a `hash()` or `hash_code()` method |
| `equality_comparable<T>` | `T` has `==` and `!=` |
| `totally_ordered<T>` | `T` has `==`, `!=`, `<`, `>`, `<=` and `>=` |
| `has_to_string<T>` | `T` has a `to_string()` or `stringify()` method, which is what [`std::core::to_string`](#stdcoreto_string) and printing in `io` look for |
| `stringifiable<T>` | `std::core::to_string` works on a `T` (`is_stringifiable`) |
| `sized<T>` | `T` has a `size()` method |
| `container<T>` | `T` is a container (`is_container`) |
| `for_each_able<T>` | A `T` can be looped over with a for-each loop (`can_for_each`) |
| `callable<F, Args...>` | An `F` can be called with arguments of the types `Args` (`is_callable`) |
| `function_like<F>` | `F` is a function, a pointer to one, a lambda or a class with `operator(())` (`is_function_like`) |
| `iterable<C>` | `C` has `begin()` and `end()` methods, so `for ... in` and the container forms of the [algorithms](algorithms.md) work on it |
| `iterator<I>` | `I` can be read with `*it`, moved on with `++it` and compared with `!=` |
| `random_access_iterator<I>` | `I` is an `iterator` that can also jump (`it + n`, `it - n`), be subtracted from another one (`last - first`) and be indexed (`it[k]`), as pointers can |

`using std::concepts::integer_type;` brings one in under its short name, so it can be written `template <integer_type T>`. The concepts follow the [traits](#stdtraits), so extending a trait also changes the concepts built on it.

## Constants

A constant type carries one value as part of its type. Each one has `value`, a `static constexpr` member holding that value; `value_type`, its type; a conversion to that type; and `()`, which gives the value.

| Type | Holds |
|---|---|
| `std::bool_constant<V>` | a `bool` |
| `std::integer_constant<T, V>` | a value of the integer type `T` |
| `std::float_constant<T, V>` | a value of the float type `T` |
| `std::char_constant<V>` | a `char` |
| `std::string_constant<V>`, `std::text_constant<V>` | a `string` or a `text` |
| `std::value_constant<T, V>` | a value of any type `T` that can be a constant |
| `std::true_type`, `std::false_type` | `std::bool_constant<true>` and `std::bool_constant<false>` |

```walnut
template <typename T>
struct is_small inherits std::bool_constant<sizeof(T) <= 4> {
} end struct is_small

template <typename T>
struct is_text_like inherits std::false_type {
} end struct is_text_like

template <>
struct is_text_like<string> inherits std::true_type {
} end struct is_text_like

function main() -> int {
    static_assert(is_small<int>::value && !is_small<long long int>::value, "sizes");
    static_assert(is_text_like<string>::value && !is_text_like<int>::value, "text");
    static_assert(std::integer_constant<long int, 7>::value == 7, "seven");
    std::string_constant<"hello">: greeting;
    string: s = greeting;
    char: c = std::char_constant<'q'>()();
    bool: yes = std::true_type();
    return 0;
} end function main
```

Here `s` is `"hello"`, `c` is `'q'` and `yes` is `true`.

- Inheriting from `std::true_type` or `std::false_type` is the usual way to write a yes-or-no question about types, with [specializations](../../documentation.md#specialization) giving the answers that differ. `is_text_like<T>::value` works in `static_assert`, `if constexpr`, `requires` clauses and [`enable_if`](#enable_if).
- The value is a template argument, so it has to be a constant: `std::string_constant<"hi">` works, `std::string_constant<name>` only if `name` is `constexpr`.

## enable_if

`std::enable_if<condition, T>` has a member type `type`, which is `T` (or `void` if `T` is left out), only when the condition is `true`. `std::enable_if_t<condition, T>` is that type. Using it in a function template's signature removes the template from a call whenever the condition is `false`; see [Type flags and SFINAE](../../documentation.md#type-flags-and-sfinae).

```walnut
template <typename T>
function half(T: x) -> std::enable_if_t<std::traits::is_integer<T>, T> {
    return x / 2;
} end function half

template <typename T>
function half(T: x) -> std::enable_if_t<std::traits::is_floating<T>, T> {
    return x / 2.0;
} end function half

function main() -> int {
    int: a = half(9);
    float: b = half(9.0);
    return 0;
} end function main
```

Here `a` is `4` and `b` is `4.5`.

## std::initializer_list

`std::initializer_list<T>` holds the values of a brace list, like C++'s `std::initializer_list`. It is how a function or constructor takes any number of values written as `{...}`:

```walnut
import module.io
import module.collections

class Bag {
public:
    std::collections::Vector<int>: items;

    constructor(int: a, int: b) {
        items.push_back(a * b);
    }

    constructor(std::initializer_list<int>: values) {
        for (int: v in values) {
            items.push_back(v);
        }
    }
} end class Bag

function total(std::initializer_list<int>: values) -> int {
    int: sum = 0;
    for (int: v in values) {
        sum += v;
    }
    return sum;
} end function total

function main() -> int {
    Bag: listed = {2, 3, 4};
    Bag: paired(2, 3);
    std::io::println(listed.items.size(), " ", paired.items[0], " ", total({1, 2, 3, 4}), " ", total({}));
    return 0;
} end function main
```

This prints `3 6 10 0`.

| Member | Gives |
|---|---|
| `size()`, `empty()` | How many values it holds |
| `begin()`, `end()`, `data()` | Pointers to the first value and past the last, so `for (T: x in list)` works |
| `[i]`, `at(i)` | The value at index `i`; an index out of range stops the program with an error |

- A brace list becomes an `initializer_list<T>` wherever one is expected: a variable (`std::initializer_list<int>: xs = {1, 2, 3};`), a function argument, or a constructor argument. Each value has to convert to `T`.
- When a class has a constructor that takes an `initializer_list<T>`, a brace list whose values all convert to `T` uses that constructor, even when another constructor takes the same number of values. Use parentheses to pick the other one: `Bag: paired(2, 3);` above. See [Classes and structs](../../documentation.md#classes-and-structs).
- The values are read-only. Copying an `initializer_list` is cheap: the copies share the same values instead of copying them.

## Function types and comparators

These names are [function types](../../documentation.md#function-types), so a parameter can say what kind of function it wants without a template. The library uses them wherever it takes a function, and they work in your own code the same way.

| Name | Is |
|---|---|
| `std::Predicate<T>` | `function(const T&) -> bool`, a test on one value |
| `std::Compare<T>` | `function(const T&, const T&) -> bool`, `true` when the first value goes before the second |
| `std::Action<T>` | `function(T&) -> void`, something done to a value, which may change it |
| `std::Transform<T, U>` | `function(const T&) -> U`, turning a `T` into a `U` |
| `std::Combine<U, T>` | `function(const U&, const T&) -> U`, folding a `T` into a running `U` |
| `std::Supplier<T>` | `function() -> T`, making a value |

A lambda or function fits when it can be called with the parameters of the type and gives something that converts to its result without loss, so `[](int: x) -> bool { ... }` is a `std::Predicate<int>` as well as `[](const int&: x) -> bool { ... }`. A `void` result accepts any function. When a function-type parameter is only called inside the function, the compiler passes the lambda straight through, so calling it costs the same as calling a template's `Compare`.

**Ready-made comparators**

| Function | Is `true` when |
|---|---|
| `std::less_than<T>(a, b)` | `a < b` |
| `std::leq<T>(a, b)` | `a <= b` (worked out as `!(b < a)`) |
| `std::greater_than<T>(a, b)` | `a > b` (worked out as `b < a`) |
| `std::geq<T>(a, b)` | `a >= b` (worked out as `!(a < b)`) |
| `std::equal<T>(a, b)` | `a == b` |
| `std::not_equal<T>(a, b)` | `!(a == b)` |

Each is a `std::Compare<T>`, so it can be passed by name: `v.sort(std::greater_than<int>)`.

| Function | Gives |
|---|---|
| `std::by<T, K>(key)` | A `std::Compare<T>` that orders values by `key(value)` |
| `std::reverse_order<T>(comp)` | A `std::Compare<T>` with `comp`'s order turned around |
| `std::negate<T>(test)` | A `std::Predicate<T>` that is `true` when `test` is `false` |

```walnut
import module.collections

struct Person {
    string: name;
    int: age = 0;
} end struct Person

function main() -> int {
    std::collections::Vector<Person>: people;
    people.push_back(Person{"Zoe", 41});
    people.push_back(Person{"Al", 19});
    people.sort(std::by<Person, int>([](const Person&: p) -> int { return p.age; }));
    people.sort(std::reverse_order<Person>(std::by<Person, string>([](const Person&: p) -> string { return p.name; })));
    std::Predicate<int>: odd = [](int: x) -> bool { return x % 2 == 1; };
    bool: even_seven = std::negate<int>(odd)(7);
    return 0;
} end function main
```

After the first `sort`, `people[0]` is `Al`; after the second, it is `Zoe`, and `even_seven` is `false`.

## Hardware numbers

| Name | Is |
|---|---|
| `std::hardware_float` | C++'s `float`: 32 bits, done by the processor |
| `std::hardware_double` | C++'s `double`: 64 bits, done by the processor |
| `std::hardware_int8`, `std::hardware_int16`, `std::hardware_int32`, `std::hardware_int64` | C++'s `int8_t` to `int64_t` |
| `std::hardware_uint8`, `std::hardware_uint16`, `std::hardware_uint32`, `std::hardware_uint64` | C++'s `uint8_t` to `uint64_t` |
| `std::hardware_int`, `std::hardware_uint` | `std::hardware_int32` and `std::hardware_uint32` |

They are much faster than Walnut's own numbers (which are Fizmo's exact multiprecision numbers), and work the way C++'s do: the floats follow IEEE 754, and the integers wrap around and can't hold special values. They count as float or integer types for every trait (`is_float<T>`, `is_integer<T>`, `is_signed<T>`, `integer_bits<T>`, `integer_traits<T>`, `float_traits<T>`, `make_unsigned<T>`, `promote<T>` and the rest), and `is_hardware<T>` picks them out. Conversions, special values and how they mix with the other number types are in [Hardware numbers](../../documentation.md#hardware-numbers).

```walnut
import module.math

function length(std::hardware_float: x, std::hardware_float: y) -> std::hardware_float {
    return std::math::sqrt(x * x + y * y);
} end function length

function checksum(std::hardware_uint32: seed, std::hardware_uint8: byte) -> std::hardware_uint32 {
    return (seed << 5) + seed + byte;
} end function checksum
```

`integer_traits<T>` has `is_hardware`, and its `has_special_values` (like `numeric_traits<T>`'s `has_infinity` and `has_nan`) is `false` for the hardware integers.

## in, not in and match

The [`in` and `not in` operators](../../documentation.md#in-and-not-in) and [`match`](../../documentation.md#match) are built on these functions in `std::core`. They can also be called directly:

| Function | Gives |
|---|---|
| `contains_in(items, value)` | Whether `items` holds `value`. It's a [hook](../../documentation.md#hooks) that tries `items.contains(value)`, then `items.has(value)`, then a search with `==` over anything `for ... in` can loop over. `x in items` calls this |
| `hash(value)` | A hash of `value` as an `unsigned long int`. It's a hook that tries `value.hash()` and then `value.hash_code()`; `std::collections::hash_of` uses it for classes and structs, so a type with either method can be a key in an unordered map or set. A `hash` overload of your own in `namespace std::core { ... }` is used before either |
| `equals_any(value, a, b, ...)` | Whether `value` equals any of the others. `x in {a, b}` calls this |
| `element_of(items)` | The first element of `items`. Throws a `std::errors::empty_sequence` when there is none |

```walnut
function main() -> int {
    array[3] int: xs = {4, 8, 15};
    bool: has = std::core::contains_in(xs, 8);
    bool: one_of = std::core::equals_any(3, 1, 2, 3);
    int: first = std::core::element_of(xs);
    return 0;
} end function main
```

Here `has` and `one_of` are `true`, and `first` is `4`.

## std::Flags

```walnut
template <typename E>
class Flags;
```

`std::Flags<E>` is a set of an enum's values stored as bits, so an enum can be a flag set without writing powers of two or `|`, `&` and `~` by hand. Each enumerator's value is its bit position: write the enum the plain way, `{ Read, Write, Exec }`, and `Read` is bit 0, `Write` bit 1 and `Exec` bit 2.

```walnut
import module.io

enum Perm { Read, Write, Exec }

function main() -> int {
    std::Flags<Perm>: p = { Perm::Read, Perm::Exec };
    p.set(Perm::Write);
    p.set(Perm::Exec, false);
    p.toggle(Perm::Read);
    bool: writes = p.is_on(Perm::Write);
    bool: safe = p.has_none(Perm::Read, Perm::Exec);
    std::Flags<Perm>: rest = std::Flags<Perm>::all() - p;
    std::Flags<Perm>: from_c = std::Flags<Perm>::from_mask(5);
    for (Perm: x in rest) {
        std::io::println(x.name());
    }
    std::io::println(p.to_string(), " / ", from_c.to_string(), " / ", p.count());
    return 0;
} end function main
```

Here `p` holds only `Write`, `writes` and `safe` are `true`, the loop prints `Read` and `Exec`, and the last line prints `Write / Read | Exec / 1`.

| Member | Does |
|---|---|
| `Flags()`, `Flags(e...)`, `= { e, ... }` | No flags, or the flags given |
| `Flags::from_mask(m)` | Flags from a raw integer, such as one from C code. Bits that no enumerator stands for are dropped |
| `Flags::all()`, `Flags::none()` | Every enumerator, or nothing |
| `set(e)`, `set(e, on)`, `clear(e)`, `toggle(e)` | Turn one flag on, on or off, off, or the other way |
| `set_all()`, `clear_all()`, `toggle_all()` | The same for every enumerator |
| `is_on(e)`, `is_off(e)` | Whether one flag is on or off |
| `has_any(...)`, `has_all(...)`, `has_none(...)` | Whether any, all or none of the given flags are on. They take another `Flags` or a list of enumerators, as in `has_any(Perm::Read, Perm::Write)` |
| `includes(other)`, `is_subset_of(other)` | Whether every flag of `other` is on here, or every flag here is on in `other` |
| `count()`, `empty()`, `full()` | How many flags are on, whether none are, whether all are |
| `mask()` | The flags as a raw unsigned integer (`mask_type`), with bit `n` for the enumerator whose value is `n` |
| `to_string()` | The names of the flags that are on, joined with `" \| "`, such as `"Read \| Exec"` |
| `for (E: e in flags)` | Goes through the flags that are on, lowest bit first |
| `\|`, `&`, `^`, `-`, `~` | Union, common flags, flags in exactly one, flags of the left without the right, and every other enumerator. Each side can be a `Flags` or one enumerator |
| `\|=`, `&=`, `^=`, `-=`, `==`, `!=` | The same, changing the left side, and comparing |

- The flags are kept in hardware words. When the largest enumerator is below 64, that's one word of the smallest size that has a bit for it (8, 16, 32 or 64 bits), so a `Flags` of up to 8 enumerators takes one byte, and `mask_type` is that word's type. From 64 up, `Flags` uses as many 64-bit words as it needs, and `mask_type` is `unsigned long long integer`.
- Every enumerator has to be at most 2047, or `Flags` gives a compile error. Enums can't have negative enumerators anyway. An enum whose enumerators are already masks, like `{ Read = 1, Write = 2, Exec = 4 }`, isn't meant for `Flags`; it works with `|`, `&` and `^` directly (see [Enums](../../documentation.md#enums)).
- `std::Flags` is part of `core`, so it needs no `import`. For bits counted by position rather than named by an enum, use [`std::collections::Bitset`](collections.md#bitset).

## Errors

Each of these has a `message` field and a `what()` method that gives it.

| Class | Thrown by |
|---|---|
| `std::errors::empty_sequence` | `std::core::element_of` on something empty |
| `std::errors::match_error` | A [`match`](../../documentation.md#match) used as an expression when no case fits and there is no `default`, or a type pattern whose value isn't of that type |
| `std::errors::precondition_error` | An [`expects`](../../documentation.md#checking-arguments-with-expects) whose condition is false and that gives a message string (or no message) instead of an error of its own |

## Reference

Every public name in `core`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `true_type` (type) | | `bool_constant<true>` | `bool_constant<true>` |
| `false_type` (type) | | `bool_constant<false>` | `bool_constant<false>` |
| `enable_if_t<Condition, T>` (type) | | `enable_if<Condition, T>::type` | `T` when `Condition` is true; otherwise the template doesn't fit |
| `Predicate<T>` (type) | | `function(const T&) -> bool` | A function that takes a `T` and gives a `bool` |
| `Compare<T>` (type) | | `function(const T&, const T&) -> bool` | A function that says whether one `T` goes before another |
| `Action<T>` (type) | | `function(T&) -> void` | A function that does something to a `T` |
| `Transform<T, U>` (type) | | `function(const T&) -> U` | A function that turns a `T` into a `U` |
| `Combine<U, T>` (type) | | `function(const U&, const T&) -> U` | A function that folds a `T` into a running `U` |
| `Supplier<T>` (type) | | `function() -> T` | A function that makes a `T` |
| `hardware_float` (type) | | `__hardware(short short float)` | The CPU's 32-bit float, fast and IEEE 754 |
| `hardware_double` (type) | | `__hardware(short float)` | The CPU's 64-bit float |
| `hardware_int8` (type) | | `__hardware(short short int)` | The CPU's 8-bit integer, wrapping on overflow |
| `hardware_int16` (type) | | `__hardware(short int)` | The CPU's 16-bit integer |
| `hardware_int32` (type) | | `__hardware(int)` | The CPU's 32-bit integer |
| `hardware_int64` (type) | | `__hardware(long int)` | The CPU's 64-bit integer |
| `hardware_uint8` (type) | | `__hardware(unsigned short short int)` | The CPU's 8-bit unsigned integer |
| `hardware_uint16` (type) | | `__hardware(unsigned short int)` | The CPU's 16-bit unsigned integer |
| `hardware_uint32` (type) | | `__hardware(unsigned int)` | The CPU's 32-bit unsigned integer |
| `hardware_uint64` (type) | | `__hardware(unsigned long int)` | The CPU's 64-bit unsigned integer |
| `hardware_int` (type) | | `hardware_int32` | The same as `hardware_int32` |
| `hardware_uint` (type) | | `hardware_uint32` | The same as `hardware_uint32` |
| `less_than<T>` | `(const T&: a, const T&: b)` | `bool` | `a < b` |
| `leq<T>` | `(const T&: a, const T&: b)` | `bool` | `a <= b` |
| `greater_than<T>` | `(const T&: a, const T&: b)` | `bool` | `a > b` |
| `geq<T>` | `(const T&: a, const T&: b)` | `bool` | `a >= b` |
| `equal<T>` | `(const T&: a, const T&: b)` | `bool` | `a == b` |
| `not_equal<T>` | `(const T&: a, const T&: b)` | `bool` | `a != b` |
| `by<T, K>` | `(std::Transform<T, K>: key)` | `std::Compare<T>` | A comparison that orders by `key(x)` |
| `reverse_order<T>` | `(std::Compare<T>: less)` | `std::Compare<T>` | A comparison in the opposite order |
| `negate<T>` | `(std::Predicate<T>: test)` | `std::Predicate<T>` | A test that gives the opposite answer |
| `npos` (variable) | `= 18446744073709551615` | `inline constexpr unsigned long int` | The largest `unsigned long int`, meaning "not found" or "no limit" |
| `move<T>` | `(T&: value)`<br>`(T&&: value)` | `T&&` | Marks a value as one that can be moved from |
| `forward<T>` | `(std::traits::discard_ref<T>&: value)`<br>`(std::traits::discard_ref<T>&&: value)` | `T&&` | Passes an argument on exactly as it was received |
| `benchmark` | `(function() -> void: work, unsigned long int: runs = 0)`<br>`(const string&: name, function() -> void: work, unsigned long int: runs = 0)` | `BenchmarkResult` | Runs `work` many times (or `runs` times) and gives how long it took |

### `std::value_constant<T, V>` (struct)

A value known while compiling, as a type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value` (field) | | `static constexpr T` | The value |
| `value_type` (type) | | `T` | The value's type |
| `operator T` | `()` | `T` | The value |
| `operator()` | `()` | `T` | The value |

### `std::bool_constant<V>` (struct)

A `bool` known while compiling, as a type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value` (field) | | `static constexpr bool` | The value |
| `value_type` (type) | | `bool` | The value's type |
| `operator bool` | `()` | `bool` | The value |
| `operator()` | `()` | `bool` | The value |

### `std::integer_constant<T, V>` (struct)

An integer known while compiling, as a type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value` (field) | | `static constexpr T` | The value |
| `value_type` (type) | | `T` | The value's type |
| `operator T` | `()` | `T` | The value |
| `operator()` | `()` | `T` | The value |

### `std::float_constant<T, V>` (struct)

A float known while compiling, as a type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value` (field) | | `static constexpr T` | The value |
| `value_type` (type) | | `T` | The value's type |
| `operator T` | `()` | `T` | The value |
| `operator()` | `()` | `T` | The value |

### `std::char_constant<V>` (struct)

A `char` known while compiling, as a type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value` (field) | | `static constexpr char` | The value |
| `value_type` (type) | | `char` | The value's type |
| `operator char` | `()` | `char` | The value |
| `operator()` | `()` | `char` | The value |

### `std::string_constant<V>` (struct)

A `string` known while compiling, as a type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value` (field) | | `static constexpr string` | The value |
| `value_type` (type) | | `string` | The value's type |
| `operator string` | `()` | `string` | The value |
| `operator()` | `()` | `string` | The value |

### `std::text_constant<V>` (struct)

A `text` known while compiling, as a type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value` (field) | | `static constexpr text` | The value |
| `value_type` (type) | | `text` | The value's type |
| `operator text` | `()` | `text` | The value |
| `operator()` | `()` | `text` | The value |

### `std::enable_if<T>` (struct)

Has a `type` only when `Condition` is true.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `type` (type) | | `T` | `T`, when the condition is true |

### `std::traits`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `is_const` (constant) |  | `constexpr bool` | Whether `T` is `const` |
| `is_volatile` (constant) |  | `constexpr bool` | Whether `T` is `volatile` |
| `is_ref` (constant) |  | `constexpr bool` | Whether `T` is a reference |
| `is_lvalue_ref` (constant) |  | `constexpr bool` | Whether `T` is an lvalue reference |
| `is_rvalue_ref` (constant) |  | `constexpr bool` | Whether `T` is an rvalue reference |
| `is_pointer` (constant) |  | `constexpr bool` | Whether `T` is a pointer |
| `is_null_pointer` (constant) |  | `constexpr bool` | Whether `T` is the type of `nullptr` |
| `is_array` (constant) |  | `constexpr bool` | Whether `T` is an array |
| `is_fixed_array` (constant) |  | `constexpr bool` | Whether `T` is an array with a size fixed while compiling |
| `is_runtime_array` (constant) |  | `constexpr bool` | Whether `T` is an array sized while running |
| `is_integer` (constant) |  | `constexpr bool` | Whether `T` is an integer type |
| `is_float` (constant) |  | `constexpr bool` | Whether `T` is a float type |
| `is_bool` (constant) |  | `constexpr bool` | Whether `T` is `bool` |
| `is_char` (constant) |  | `constexpr bool` | Whether `T` is a character type |
| `is_string` (constant) |  | `constexpr bool` | Whether `T` is `string` (not `text` or `string_view`) |
| `is_text` (constant) |  | `constexpr bool` | Whether `T` is `text` |
| `is_string_view` (constant) |  | `constexpr bool` | Whether `T` is `string_view` |
| `is_enum` (constant) |  | `constexpr bool` | Whether `T` is an enum |
| `is_class` (constant) |  | `constexpr bool` | Whether `T` is a class |
| `is_struct` (constant) |  | `constexpr bool` | Whether `T` is a struct |
| `is_union` (constant) |  | `constexpr bool` | Whether `T` is a union |
| `is_variant` (constant) |  | `constexpr bool` | Whether `T` is a `variant(...)` |
| `is_function` (constant) |  | `constexpr bool` | Whether `T` is a function type |
| `is_closure` (constant) |  | `constexpr bool` | Whether `T` is a lambda's type |
| `is_void` (constant) |  | `constexpr bool` | Whether `T` is `void` |
| `is_dynamic` (constant) |  | `constexpr bool` | Whether `T` is `var` |
| `is_special` (constant) |  | `constexpr bool` | Whether `T` is a special value type such as `undefined` |
| `is_abstract` (constant) |  | `constexpr bool` | Whether `T` has a pure virtual method |
| `is_polymorphic` (constant) |  | `constexpr bool` | Whether `T` has a virtual method |
| `is_empty` (constant) |  | `constexpr bool` | Whether `T` has no data |
| `is_native` (constant) |  | `constexpr bool` | Whether `T` is a C++ class used from Walnut |
| `is_signed` (constant) |  | `constexpr bool` | Whether `T` can be negative |
| `is_unsigned` (constant) |  | `constexpr bool` | Whether `T` can't be negative |
| `is_floating` (constant) |  | `constexpr bool` | Whether `T` is a float type |
| `is_number` (constant) |  | `constexpr bool` | Whether `T` is a number type |
| `is_arithmetic` (constant) |  | `constexpr bool` | Whether `T` is a number, `bool` or `char` type |
| `is_signed_integer` (constant) |  | `constexpr bool` | Whether `T` is a signed integer type |
| `is_unsigned_integer` (constant) |  | `constexpr bool` | Whether `T` is an unsigned integer type |
| `is_signed_float` (constant) |  | `constexpr bool` | Whether `T` is a signed float type |
| `is_unsigned_float` (constant) |  | `constexpr bool` | Whether `T` is an unsigned float type |
| `is_reference` (constant) |  | `constexpr bool` | Whether `T` is a reference |
| `is_character` (constant) |  | `constexpr bool` | Whether `T` is a character type |
| `is_boolean` (constant) |  | `constexpr bool` | Whether `T` is `bool` |
| `is_text_like` (constant) |  | `constexpr bool` | Whether `T` is `string`, `text` or `char` |
| `is_scalar` (constant) |  | `constexpr bool` | Whether `T` is a number, `bool`, `char`, enum or pointer |
| `is_fundamental` (constant) |  | `constexpr bool` | Whether `T` is a built-in type |
| `is_compound` (constant) |  | `constexpr bool` | Whether `T` isn't a built-in type |
| `is_object` (constant) |  | `constexpr bool` | Whether `T` is a type that values can have |
| `is_record` (constant) |  | `constexpr bool` | Whether `T` is a class, struct or union |
| `is_callable_type` (constant) |  | `constexpr bool` | Whether `T` is a function or lambda type |
| `is_default_constructible` (constant) |  | `constexpr bool` | Whether `T` can be made with no arguments |
| `is_copy_constructible` (constant) |  | `constexpr bool` | Whether `T` can be copied |
| `is_move_constructible` (constant) |  | `constexpr bool` | Whether `T` can be moved |
| `is_copy_assignable` (constant) |  | `constexpr bool` | Whether `T` can be copy-assigned |
| `is_move_assignable` (constant) |  | `constexpr bool` | Whether `T` can be move-assigned |
| `is_constructible` (constant) |  | `constexpr bool` | Whether `T` can be made from `Args` |
| `is_nothrow_constructible` (constant) |  | `constexpr bool` | Whether `T` can be made from `Args` without throwing |
| `is_constexpr_constructible` (constant) |  | `constexpr bool` | Whether `T` can be made from `Args` while compiling |
| `is_nothrow_default_constructible` (constant) |  | `constexpr bool` | Whether `T` can be made with no arguments without throwing |
| `is_nothrow_copy_constructible` (constant) |  | `constexpr bool` | Whether `T` can be copied without throwing |
| `is_nothrow_move_constructible` (constant) |  | `constexpr bool` | Whether `T` can be moved without throwing |
| `is_constexpr_default_constructible` (constant) |  | `constexpr bool` | Whether `T` can be made with no arguments while compiling |
| `is_constexpr_copy_constructible` (constant) |  | `constexpr bool` | Whether `T` can be copied while compiling |
| `is_constexpr_move_constructible` (constant) |  | `constexpr bool` | Whether `T` can be moved while compiling |
| `is_assignable` (constant) |  | `constexpr bool` | Whether A `U` can be assigned to a `T` |
| `is_nothrow_assignable` (constant) |  | `constexpr bool` | Whether A `U` can be assigned to a `T` without throwing |
| `is_constexpr_assignable` (constant) |  | `constexpr bool` | Whether A `U` can be assigned to a `T` while compiling |
| `is_nothrow_copy_assignable` (constant) |  | `constexpr bool` | Whether `T` can be copy-assigned without throwing |
| `is_nothrow_move_assignable` (constant) |  | `constexpr bool` | Whether `T` can be move-assigned without throwing |
| `is_constexpr_copy_assignable` (constant) |  | `constexpr bool` | Whether `T` can be copy-assigned while compiling |
| `is_constexpr_move_assignable` (constant) |  | `constexpr bool` | Whether `T` can be move-assigned while compiling |
| `is_destructible` (constant) |  | `constexpr bool` | Whether `T` can be destroyed |
| `is_nothrow_destructible` (constant) |  | `constexpr bool` | Whether `T` can be destroyed without throwing |
| `is_copyable` (constant) |  | `constexpr bool` | Whether `T` can be copied and copy-assigned |
| `is_movable` (constant) |  | `constexpr bool` | Whether `T` can be moved and move-assigned |
| `is_equality_comparable` (constant) |  | `constexpr bool` | Whether `T` has `==` and `!=` |
| `is_totally_ordered` (constant) |  | `constexpr bool` | Whether `T` has every comparison |
| `is_iterable` (constant) |  | `constexpr bool` | Whether `T` has `begin()` and `end()` |
| `is_iterator` (constant) |  | `constexpr bool` | Whether `T` works as an iterator |
| `is_random_access_iterator` (constant) |  | `constexpr bool` | Whether `T` is an iterator that can jump |
| `has_to_string` (constant) |  | `constexpr bool` | Whether `T` has a `to_string()` method |
| `is_hashable` (constant) |  | `constexpr bool` | Whether `T` can be hashed for unordered maps and sets |
| `is_container` (constant) |  | `constexpr bool` | Whether `T` has `size()` and can be looped over |
| `is_stringifiable` (constant) |  | `constexpr bool` | Whether `std::core::to_string` works on `T` |
| `can_for_each` (constant) | `= __can_for_each(T)` | `constexpr bool` | Whether `T` works in a for-each loop |
| `is_callable` (constant) | `= __is_callable(F, Args...)` | `constexpr bool` | Whether `F` can be called with `Args` |
| `is_function_like` (constant) | `= __is_function_like(F)` | `constexpr bool` | Whether `F` can be called |
| `has_operator` (constant) | `= __has_operator(Op, A, B...)` | `constexpr bool` | Whether The operator `Op` works on `A` and `B` |
| `overloads_operator` (constant) | `= __overloads_operator(Op, A, B...)` | `constexpr bool` | Whether The operator `Op` works on `A` and `B` through an operator function someone wrote |
| `is_same` (constant) |  | `constexpr bool` | Whether `A` and `B` are the same type |
| `is_convertible` (constant) |  | `constexpr bool` | Whether `From` converts to `To` |
| `is_base_of` (constant) |  | `constexpr bool` | Whether `Base` is a base class of `Derived` |
| `is_derived_from` (constant) |  | `constexpr bool` | Whether `Derived` inherits from `Base` |
| `is_same_ignoring_cv` (constant) |  | `constexpr bool` | Whether `A` and `B` are the same apart from `const` and `volatile` |
| `is_same_decayed` (constant) |  | `constexpr bool` | Whether `A` and `B` are the same once decayed |
| `is_builtin_integer` (constant) | `= __is_integer(T)` | `constexpr bool` | Whether `T` is one of Walnut's integer types |
| `is_builtin_float` (constant) | `= __is_float(T)` | `constexpr bool` | Whether `T` is one of Walnut's float types |
| `is_builtin_number` (constant) | `= __is_integer(T) \|\| __is_float(T)` | `constexpr bool` | Whether `T` is one of Walnut's number types |
| `integer_rank` (constant) |  | `constexpr unsigned int` | The width step of an integer type: `short short int` is 0, `int` is 2, each wider type adds one |
| `float_rank` (constant) |  | `constexpr unsigned int` | The width step of a float type: `short short float` is 0, `float` is 2, each wider type adds one |
| `integer_bits` (constant) |  | `constexpr unsigned int` | How many bits an integer type has |
| `integer_digits10` (constant) |  | `constexpr unsigned int` | Decimal digits an integer type always holds |
| `float_bits` (constant) |  | `constexpr unsigned int` | How many bits a float type has |
| `float_mantissa_bits` (constant) |  | `constexpr unsigned int` | The stored mantissa bits |
| `float_exponent_bits` (constant) |  | `constexpr unsigned int` | The exponent bits |
| `float_digits10` (constant) |  | `constexpr unsigned int` | Decimal digits that always survive a round trip |
| `float_max_digits10` (constant) |  | `constexpr unsigned int` | Decimal digits needed to write any value exactly |
| `float_exponent_bias` (constant) |  | `constexpr unsigned int` | The exponent bias |
| `float_max_exponent` (constant) |  | `constexpr unsigned int` | The largest binary exponent |
| `float_min_exponent` (constant) |  | `constexpr int` | The smallest normal binary exponent |
| `float_max_exponent10` (constant) |  | `constexpr unsigned int` | The largest power of 10 that stays finite |
| `float_min_exponent10` (constant) |  | `constexpr int` | The smallest power of 10 that stays normal |
| `float_epsilon` (constant) |  | `constexpr T` | The gap between 1 and the next float |
| `float_min` (constant) |  | `constexpr T` | The smallest positive normal value |
| `float_max` (constant) |  | `constexpr T` | The largest finite value |
| `float_lowest` (constant) |  | `constexpr T` | The most negative finite value |
| `float_subnormal_min` (constant) |  | `constexpr T` | The smallest positive subnormal value |
| `is_hardware` (constant) | `= __is_hardware(T)` | `constexpr bool` | Whether `T` is a hardware number type |
| `is_hardware_int` (constant) | `= __is_hardware(T) && __is_integer(T)` | `constexpr bool` | Whether `T` is a hardware integer |
| `is_hardware_float` (constant) | `= __is_hardware(T) && __is_float(T)` | `constexpr bool` | Whether `T` is a hardware float |
| `array_extent` (constant) |  | `constexpr unsigned int` | How many elements an array type has |
| `enum_min` (constant) | `= __enum_min(T)` | `constexpr __underlying_type(T)` | The smallest enumerator value |
| `enum_max` (constant) | `= __enum_max(T)` | `constexpr __underlying_type(T)` | The largest enumerator value |
| `enum_bits` (constant) | `= __enum_bits(T)` | `constexpr unsigned long long integer` | A mask with a bit for each enumerator |
| `discard_volatile<T>` (type) | | `__discard_volatile(T)` | `T` without `volatile` |
| `discard_cv<T>` (type) | | `__discard_cv(T)` | `T` without `const` and `volatile` |
| `discard_ref<T>` (type) | | `__discard_ref(T)` | `T` without a reference |
| `discard_pointer<T>` (type) | | `__discard_pointer(T)` | The type a pointer points to |
| `decay<T>` (type) | | `__decay(T)` | `T` without reference, `const` and `volatile`, with arrays as pointers |
| `add_const<T>` (type) | | `__add_const(T)` | `const T` |
| `add_volatile<T>` (type) | | `__add_volatile(T)` | `volatile T` |
| `add_ref<T>` (type) | | `__add_ref(T)` | `T&` |
| `add_rvalue_ref<T>` (type) | | `__add_rvalue_ref(T)` | `T&&` |
| `add_pointer<T>` (type) | | `__add_pointer(T)` | `T*` |
| `make_signed<T>` (type) | | `std::traits::extend::make_signed<T>::type` | The signed integer type of the same width |
| `make_unsigned<T>` (type) | | `std::traits::extend::make_unsigned<T>::type` | The unsigned integer type of the same width |
| `element_type<T>` (type) | | `std::traits::extend::element_type<T>::type` | The element type of an array, pointer or container |
| `underlying_type<T>` (type) | | `std::traits::extend::underlying_type<T>::type` | The integer type an enum is stored as |
| `return_type<T>` (type) | | `std::traits::extend::return_type<T>::type` | The type a function type returns |
| `promote<T>` (type) | | `std::traits::extend::promote<T>::type` | The next wider type of the same kind |
| `demote<T>` (type) | | `std::traits::extend::demote<T>::type` | The next narrower type of the same kind |
| `int_from_float<T>` (type) | | `std::traits::extend::int_from_float<T>::type` | The integer type as wide as a float type |
| `float_from_int<T>` (type) | | `std::traits::extend::float_from_int<T>::type` | The float type as wide as an integer type |
| `common_type<Ts>` (type) | | `std::traits::extend::common_type<Ts...>::type` | The type both `A` and `B` convert to |
| `conditional<Condition, A, B>` (type) | | `__conditional(Condition, A, B)` | `A` when the condition is true, otherwise `B` |

### `std::traits::op`: 40 types

One tag per operator, such as `op::add` for `+` and `op::subscript` for `[]`, for `has_operator` and `overloads_operator`.

| Type | Made with | What it is |
|---|---|---|
| `add` |  | `+` |
| `subtract` |  | `-` |
| `multiply` |  | `*` |
| `divide` |  | `/` |
| `modulo` |  | `%` |
| `power` |  | `**` |
| `equal` |  | `==` |
| `not_equal` |  | `!=` |
| `less` |  | `<` |
| `greater` |  | `>` |
| `less_equal` |  | `<=` |
| `greater_equal` |  | `>=` |
| `logical_and` |  | `&&` |
| `logical_or` |  | `\|\|` |
| `logical_not` |  | `!` |
| `bit_and` |  | `&` |
| `bit_or` |  | `\|` |
| `bit_xor` |  | `^` |
| `bit_not` |  | `~` |
| `shift_left` |  | `<<` |
| `shift_right` |  | `>>` |
| `assign` |  | `=` |
| `add_assign` |  | `+=` |
| `subtract_assign` |  | `-=` |
| `multiply_assign` |  | `*=` |
| `divide_assign` |  | `/=` |
| `modulo_assign` |  | `%=` |
| `power_assign` |  | `**=` |
| `bit_and_assign` |  | `&=` |
| `bit_or_assign` |  | `\|=` |
| `bit_xor_assign` |  | `^=` |
| `shift_left_assign` |  | `<<=` |
| `shift_right_assign` |  | `>>=` |
| `negate` |  | `-x` |
| `positive` |  | `+x` |
| `increment` |  | `++` |
| `decrement` |  | `--` |
| `dereference` |  | `*x` |
| `subscript` |  | `[]` |
| `call` |  | `()` |

### `std::traits::integer_traits<T>` (struct)

Facts about an integer type, like C++'s `numeric_limits`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `type` (type) | | `T` | The type |
| `unsigned_type` (type) | | `std::traits::make_unsigned<T>` | The unsigned type of the same width |
| `signed_type` (type) | | `std::traits::make_signed<T>` | The signed type of the same width |
| `bits` (field) | | `static constexpr unsigned int` | How many bits |
| `bytes` (field) | | `static constexpr unsigned int` | How many bytes |
| `rank` (field) | | `static constexpr unsigned int` | The same as `integer_rank` |
| `is_signed` (field) | | `static constexpr bool` | Whether it can be negative |
| `digits` (field) | | `static constexpr unsigned int` | Value bits, not counting the sign |
| `digits10` (field) | | `static constexpr unsigned int` | Decimal digits it can always hold |
| `radix` (field) | | `static constexpr unsigned int` | 2 |
| `has_special_values` (field) | | `static constexpr bool` | Whether it can hold `inf`, `undefined` and the other special values |
| `is_hardware` (field) | | `static constexpr bool` | Whether it's a hardware type |
| `max` (field) | | `static constexpr T` | The largest value |
| `min` (field) | | `static constexpr T` | The smallest value |
| `lowest` (field) | | `static constexpr T` | The most negative value |
| `zero` (field) | | `static constexpr T` | 0 |
| `one` (field) | | `static constexpr T` | 1 |
| `is_integer` (field) | | `static constexpr bool` | Whether it holds only whole numbers |
| `is_exact` (field) | | `static constexpr bool` | Whether arithmetic is exact |
| `is_bounded` (field) | | `static constexpr bool` | Whether its range is finite |

### `std::traits::float_traits<T>` (struct)

Facts about a float type.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `type` (type) | | `T` | The type |
| `bits` (field) | | `static constexpr unsigned int` | How many bits |
| `bytes` (field) | | `static constexpr unsigned int` | How many bytes |
| `rank` (field) | | `static constexpr unsigned int` | The same as `float_rank` |
| `is_signed` (field) | | `static constexpr bool` | Whether it can be negative |
| `mantissa_bits` (field) | | `static constexpr unsigned int` | The stored mantissa bits |
| `exponent_bits` (field) | | `static constexpr unsigned int` | The exponent bits |
| `digits` (field) | | `static constexpr unsigned int` | Value bits, not counting the sign |
| `digits10` (field) | | `static constexpr unsigned int` | Decimal digits it can always hold |
| `max_digits10` (field) | | `static constexpr unsigned int` | Decimal digits needed to write any value exactly |
| `radix` (field) | | `static constexpr unsigned int` | 2 |
| `exponent_bias` (field) | | `static constexpr unsigned int` | The exponent bias |
| `max_exponent` (field) | | `static constexpr unsigned int` | The largest binary exponent |
| `min_exponent` (field) | | `static constexpr int` | The smallest normal binary exponent |
| `max_exponent10` (field) | | `static constexpr unsigned int` | The largest decimal exponent |
| `min_exponent10` (field) | | `static constexpr int` | The smallest normal decimal exponent |
| `has_infinity` (field) | | `static constexpr bool` | Whether it has infinity |
| `has_nan` (field) | | `static constexpr bool` | Whether it has NaN |
| `has_subnormals` (field) | | `static constexpr bool` | Whether it has subnormals |
| `has_special_values` (field) | | `static constexpr bool` | Whether it can hold `inf`, `undefined` and the other special values |
| `is_integer` (field) | | `static constexpr bool` | Whether it holds only whole numbers |
| `is_exact` (field) | | `static constexpr bool` | Whether arithmetic is exact |
| `is_bounded` (field) | | `static constexpr bool` | Whether its range is finite |
| `epsilon` (static) | `()` | `T` | The gap between 1 and the next value |
| `min` (static) | `()` | `T` | The smallest positive normal value |
| `max` (static) | `()` | `T` | The largest value |
| `lowest` (static) | `()` | `T` | The most negative value |
| `subnormal_min` (static) | `()` | `T` | The smallest positive subnormal |
| `infinity` (static) | `()` | `T` | Positive infinity |
| `nan` (static) | `()` | `T` | A quiet NaN |
| `round_error` (static) | `()` | `T` | The largest rounding error, 0.5 |

### `std::traits::numeric_traits<T>` (struct)

Facts about any number type, like C++'s `numeric_limits`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `type` (type) | | `T` | The type |
| `bits` (field) | | `static constexpr unsigned int` | How many bits |
| `bytes` (field) | | `static constexpr unsigned int` | How many bytes |
| `is_signed` (field) | | `static constexpr bool` | Whether it can be negative |
| `is_integer` (field) | | `static constexpr bool` | Whether it holds only whole numbers |
| `is_exact` (field) | | `static constexpr bool` | Whether arithmetic is exact |
| `is_bounded` (field) | | `static constexpr bool` | Whether its range is finite |
| `radix` (field) | | `static constexpr unsigned int` | 2 |
| `digits` (field) | | `static constexpr unsigned int` | Value bits, not counting the sign |
| `digits10` (field) | | `static constexpr unsigned int` | Decimal digits it can always hold |
| `max_digits10` (field) | | `static constexpr unsigned int` | Decimal digits needed to write any value exactly |
| `min_exponent` (field) | | `static constexpr int` | The smallest normal binary exponent |
| `max_exponent` (field) | | `static constexpr unsigned int` | The largest binary exponent |
| `min_exponent10` (field) | | `static constexpr int` | The smallest normal decimal exponent |
| `max_exponent10` (field) | | `static constexpr unsigned int` | The largest decimal exponent |
| `has_infinity` (field) | | `static constexpr bool` | Whether it has infinity |
| `has_nan` (field) | | `static constexpr bool` | Whether it has NaN |
| `has_subnormals` (field) | | `static constexpr bool` | Whether it has subnormals |
| `has_special_values` (field) | | `static constexpr bool` | Whether it can hold `inf`, `undefined` and the other special values |
| `max` (static) | `()` | `T` | The largest value |
| `min` (static) | `()` | `T` | The smallest positive normal value for floats, the smallest value for integers |
| `lowest` (static) | `()` | `T` | The most negative value |
| `epsilon` (static) | `()` | `T` | The gap between 1 and the next value |
| `round_error` (static) | `()` | `T` | The largest rounding error, 0.5 |
| `subnormal_min` (static) | `()` | `T` | The smallest positive subnormal |
| `infinity` (static) | `()` | `T` | Positive infinity |
| `nan` (static) | `()` | `T` | A quiet NaN |

### `std::concepts`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `same_as<T, U>` (concept) | | `bool` | True when `T` and `U` are the same type |
| `same_as_ignoring_cv<T, U>` (concept) | | `bool` | True when `T` and `U` are the same apart from `const` and `volatile` |
| `same_as_decayed<T, U>` (concept) | | `bool` | True when `T` and `U` are the same once decayed |
| `convertible_to<From, To>` (concept) | | `bool` | True when `From` converts to `To` |
| `derived_from<Derived, Base>` (concept) | | `bool` | True when `Derived` inherits from `Base` |
| `integer_type<T>` (concept) | | `bool` | True when `T` is an integer type |
| `signed_integer<T>` (concept) | | `bool` | True when `T` is a signed integer type |
| `unsigned_integer<T>` (concept) | | `bool` | True when `T` is an unsigned integer type |
| `floating_point<T>` (concept) | | `bool` | True when `T` is a float type |
| `real_float<T>` (concept) | | `bool` | True when `T` is a real float type |
| `number<T>` (concept) | | `bool` | True when `T` is a number type |
| `arithmetic<T>` (concept) | | `bool` | True when `T` is a number, `bool` or `char` |
| `bool_type<T>` (concept) | | `bool` | True when `T` is `bool` |
| `char_type<T>` (concept) | | `bool` | True when `T` is a character type |
| `string_like<T>` (concept) | | `bool` | True when `T` is `string` or `text` |
| `enumeration<T>` (concept) | | `bool` | True when `T` is an enum |
| `class_type<T>` (concept) | | `bool` | True when `T` is a class or struct |
| `scalar<T>` (concept) | | `bool` | True when `T` is a scalar |
| `pointer<T>` (concept) | | `bool` | True when `T` is a pointer |
| `default_constructible<T>` (concept) | | `bool` | True when `T` can be made with no arguments |
| `copy_constructible<T>` (concept) | | `bool` | True when `T` can be copied |
| `move_constructible<T>` (concept) | | `bool` | True when `T` can be moved |
| `copy_assignable<T>` (concept) | | `bool` | True when `T` can be copy-assigned |
| `move_assignable<T>` (concept) | | `bool` | True when `T` can be move-assigned |
| `copyable<T>` (concept) | | `bool` | True when `T` can be copied and copy-assigned |
| `movable<T>` (concept) | | `bool` | True when `T` can be moved and move-assigned |
| `hashable<T>` (concept) | | `bool` | True when `T` can be hashed |
| `equality_comparable<T>` (concept) | | `bool` | True when `T` has `==` and `!=` |
| `totally_ordered<T>` (concept) | | `bool` | True when `T` has every comparison |
| `has_to_string<T>` (concept) | | `bool` | True when `T` has `to_string()` |
| `sized<T>` (concept) | | `bool` | True when `T` has `size()` |
| `container<T>` (concept) | | `bool` | True when `T` is a container |
| `for_each_able<T>` (concept) | | `bool` | True when `T` works in a for-each loop |
| `stringifiable<T>` (concept) | | `bool` | True when `std::core::to_string` works on `T` |
| `callable<F, Args>` (concept) | | `bool` | True when `F` can be called with `Args` |
| `function_like<F>` (concept) | | `bool` | True when `F` can be called |
| `iterable<C>` (concept) | | `bool` | True when `T` has `begin()` and `end()` |
| `iterator<I>` (concept) | | `bool` | True when `I` works as an iterator: `*it`, `++it` and `!=` |
| `random_access_iterator<I>` (concept) | | `bool` | True when `I` is an iterator that can jump |

### `std::initializer_list<T>` (class)

The values written in `{ ... }`, as a function or constructor receives them.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `initializer_list(...)` | `()`<br>`(T...: items)` | — | An empty list |
| `size` | `()` | `unsigned long int` | How many values |
| `begin` | `()` | `const T*` | The first value |
| `end` | `()` | `const T*` | Just past the last value |
| `at` | `(unsigned long int: index)` | `const T&` | Value `i`, checked |
| `empty` | `()` | `bool` | Whether there are none |
| `data` | `()` | `const T*` | A pointer to the values |
| `operator[]` | `(unsigned long int: index)` | `const T&` | Value `i` |

### `std::errors::empty_sequence` (class)

Thrown by `element_of` on an empty sequence.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `empty_sequence(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::errors::match_error` (class)

Thrown when a `match` has no case for the value.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `match_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::errors::precondition_error` (class)

Thrown when an `expects` check fails and the `expects` gives only a message.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `precondition_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::core`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `move<T>` | `(T&: value)`<br>`(T&&: value)` | `T&&` | Marks a value as one that can be moved from |
| `forward<T>` | `(std::traits::discard_ref<T>&: value)`<br>`(std::traits::discard_ref<T>&&: value)` | `T&&` | Passes an argument on exactly as it was received |
| `to_string<T>` | `(const T&: value)` | `string` | A number, `bool`, `char`, `string`, `text`, enum or `var` as text, or a class's own `to_string()` |
| `is_integer<T>` | `(T: x)` | `bool` | Whether a number is whole |
| `is_even<T>` | `(T: x)` | `bool` | Whether a number is even |
| `is_odd<T>` | `(T: x)` | `bool` | Whether a number is odd |
| `is_zero<T>` | `(T: x)` | `bool` | Whether it's 0 |
| `is_nonzero<T>` | `(T: x)` | `bool` | Whether it isn't 0 |
| `is_positive<T>` | `(T: x)` | `bool` | Whether it's above 0 |
| `is_negative<T>` | `(T: x)` | `bool` | Whether it's below 0 |
| `is_nonnegative<T>` | `(T: x)` | `bool` | Whether it's 0 or more |
| `is_nonpositive<T>` | `(T: x)` | `bool` | Whether it's 0 or less |
| `is_finite<T>` | `(T: x)` | `bool` | Whether it's an ordinary number |
| `is_infinite<T>` | `(T: x)` | `bool` | Whether it's `inf` or `-inf` |
| `is_nan<T>` | `(T: x)` | `bool` | Whether it's NaN |
| `is_undefined<T>` | `(T: x)` | `bool` | Whether it's `undefined` |
| `is_indeterminate<T>` | `(T: x)` | `bool` | Whether it's `indeterminate` |
| `is_special<T>` | `(T: x)` | `bool` | Whether it's any special value |
| `is_power_of_two<T>` | `(T: x)` | `bool` | Whether it's a power of two |
| `is_multiple_of<T>` | `(T: x, T: n)` | `bool` | Whether `n` divides it |
| `is_between<T>` | `(T: x, T: low, T: high)` | `bool` | Whether it's from `low` to `high` |
| `is_normal<T>` | `(T: x)` | `bool` | Whether a float is normal |
| `is_subnormal<T>` | `(T: x)` | `bool` | Whether a float is subnormal |
| `contains_in<C, T>` | `(const C&: items, const T&: value)` | `bool` | Whether `items` holds `value`, by its `contains` or `has` method or by searching; `x in items` calls this (a hook) |
| `hash<T>` | `(const T&: value)` | `unsigned long int` | A hash by the type's `hash()` or `hash_code()` method (a hook) |
| `element_of<T>` | `(iterable<T>: items)` | `T` | The first element; throws `empty_sequence` when there is none |
| `equals_any<T, Ts>` | `(const T&: value, const Ts&...: options)` | `bool` | Whether `value` equals any of the others; `x in {a, b}` calls this |

### `std::BenchmarkResult` (struct)

What `benchmark` gives.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `name` (field) | | `string` | The name given |
| `runs` (field) | | `unsigned long int` | How many runs |
| `total_ns` (field) | | `unsigned long int` | The total time in nanoseconds |
| `best_ns` (field) | | `unsigned long int` | The fastest run |
| `worst_ns` (field) | | `unsigned long int` | The slowest run |
| `average_ns` | `()` | `unsigned long int` | The average run |
| `runs_per_second` | `()` | `unsigned long int` | How many runs fit in a second |
| `to_string` | `()` | `string` | A summary |

### `std::Flags<E>` (class)

A set of an enum's values, stored as bits.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `enum_type` (type) | | `E` | The enum |
| `word_type` (type) | |  | The integer type the bits are kept in |
| `mask_type` (type) | |  | The raw mask type |
| `word_bits` (field) | | `static constexpr unsigned long int` | Bits per word |
| `word_count` (field) | | `static constexpr unsigned long int` | How many words |
| `Flags(...)` | `()`<br>`(E...: values)` | — | No flags, or the flags given |
| `from_mask` (static) | `(mask_type: mask)` | `Flags` | Flags from a raw integer, dropping bits no enumerator stands for |
| `all` (static) | `()` | `Flags` | Every enumerator |
| `none` (static) | `()` | `Flags` | No flags |
| `mask` | `()` | `mask_type` | The flags as a raw unsigned integer |
| `set` | `(E: e)`<br>`(E: e, bool: on)` | `Flags&` | Turns a flag on, or on or off |
| `clear` | `(E: e)` | `Flags&` | Turns a flag off |
| `toggle` | `(E: e)` | `Flags&` | Flips a flag |
| `set_all` | `()` | `Flags&` | Turns every flag on |
| `clear_all` | `()` | `Flags&` | Turns every flag off |
| `toggle_all` | `()` | `Flags&` | Flips every flag |
| `is_on` | `(E: e)` | `bool` | Whether a flag is on |
| `is_off` | `(E: e)` | `bool` | Whether a flag is off |
| `has_any` | `(const Flags&: other)`<br>`(E...: values)` | `bool` | Whether any of the given flags is on |
| `has_all` | `(const Flags&: other)`<br>`(E...: values)` | `bool` | Whether all of the given flags are on |
| `has_none` | `(const Flags&: other)`<br>`(E...: values)` | `bool` | Whether none of the given flags is on |
| `includes` | `(const Flags&: other)` | `bool` | Whether every flag of `other` is on here |
| `is_subset_of` | `(const Flags&: other)` | `bool` | Whether every flag here is on in `other` |
| `count` | `()` | `unsigned int` | How many flags are on |
| `empty` | `()` | `bool` | Whether none are on |
| `full` | `()` | `bool` | Whether all are on |
| `begin` | `()` | `Step` | The first flag that's on, for `for` loops |
| `end` | `()` | `Step` | Past the last flag |
| `to_string` | `()` | `string` | The names of the flags that are on, such as `"Read \| Exec"` |
| `operator==` | `(const Flags&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Flags&: other)` | `bool` | True when the two differ |
| `operator\|=` | `(const Flags&: other)`<br>`(E: e)` | `Flags&` | `a \|= b` is `a = a \| b` |
| `operator&=` | `(const Flags&: other)`<br>`(E: e)` | `Flags&` | `a &= b` is `a = a & b` |
| `operator^=` | `(const Flags&: other)`<br>`(E: e)` | `Flags&` | `a ^= b` is `a = a ^ b` |
| `operator-=` | `(const Flags&: other)`<br>`(E: e)` | `Flags&` | `a -= b` is `a = a - b` |
| `operator\|` | `(const Flags&: other)`<br>`(E: e)` | `Flags` | Union |
| `operator&` | `(const Flags&: other)`<br>`(E: e)` | `Flags` | The flags in both |
| `operator^` | `(const Flags&: other)`<br>`(E: e)` | `Flags` | The flags in exactly one |
| `operator-` | `(const Flags&: other)`<br>`(E: e)` | `Flags` | The flags of the left without the right |
| `operator~` | `()` | `Flags` | Every other enumerator |

### `std::Flags::Step` (class)

The iterator a `for` loop over `Flags` uses.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `owner` (field) | | `const Flags*` | The flags |
| `at` (field) | | `unsigned long int` | The current bit |
| `Step(...)` | `(const Flags*: o, unsigned long int: a)` | — | An iterator at a bit |
| `operator!=` | `(const Step&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Step&` | Steps to the next flag that's on |
| `operator*` | `()` | `E` | The current flag |
