# The Walnut Language

This is the reference for everything Walnut can do. For installing Walnut and running the compiler, see [README.md](README.md).

Walnut is statically typed and compiles to C++. Its numbers are [Fizmo](https://github.com/ThatNewCoderJSCpp/Fizmo) multiprecision numbers, so every integer and float has the same exact width on every platform.

This file describes the language itself. Walnut's library is documented separately, one page per module, in [Documentation/Library](Documentation/Library/README.md); `core` comes with every program without an `import`, and other modules such as `io` and `collections` are imported by name. Output, files and other system access come from C or C++ code you call directly; see [Calling C and C++](#calling-c-and-c).

## Contents

1. [A first program](#a-first-program)
2. [Source files](#source-files)
3. [Types](#types)
4. [Variables](#variables)
5. [References and pointers](#references-and-pointers)
6. [Arrays](#arrays)
7. [Strings, text and characters](#strings-text-and-characters)
8. [Enums, aliases, variants and unions](#enums-aliases-variants-and-unions)
9. [Operators](#operators)
10. [Conversions and casts](#conversions-and-casts)
11. [Checking types with is, as and can](#checking-types-with-is-as-and-can)
12. [Control flow](#control-flow)
13. [Functions](#functions)
14. [Exceptions](#exceptions)
15. [Templates and concepts](#templates-and-concepts)
16. [Lambdas](#lambdas)
17. [Coroutines](#coroutines)
18. [Classes and structs](#classes-and-structs)
19. [Copying and moving](#copying-and-moving)
20. [Inheritance](#inheritance)
21. [Interfaces](#interfaces)
22. [Operator overloading](#operator-overloading)
23. [Compile-time code](#compile-time-code)
24. [Type operations and traits](#type-operations-and-traits)
25. [Namespaces](#namespaces)
26. [Files, imports and modules](#files-imports-and-modules)
27. [Calling C and C++](#calling-c-and-c)
28. [The preprocessor](#the-preprocessor)
29. [Safe code](#safe-code)
30. [The command line](#the-command-line)
31. [Left out on purpose](#left-out-on-purpose)

## A first program

```walnut
extern "C" function puts(string: line) -> int;

function main() -> int {
    puts("Hello, Walnut!");
    return 0;
} end function main
```

`walnut run hello.wal` prints `Hello, Walnut!`. `puts` is the C library's function; the `extern "C"` line declares it so Walnut can call it.

`main` returns the program's exit code. It is optional: a file made only of top-level statements runs from top to bottom like a script.

Most examples below don't print anything. They state the values their variables end up with.

## Source files

Walnut files end in `.wal`. Walnut header files, which are meant to be included or imported rather than compiled on their own, end in `.walh`; see [Header files](#header-files).

**Statements** end with `;`. Extra semicolons (`;;`) are allowed.

**Comments**
- `//` runs to the end of the line.
- `/* ... */` can span lines, and block comments nest.

**Blocks** are written with `{ }`. A block can be empty, on one line (`{ }`) or across several.

**Named declarations end with `end`.** Functions, classes, structs, unions and namespaces close with `end <kind> <name>`, and the name must match the opening name:

```walnut
namespace shapes {
    function area(int: w, int: h) -> int {
        return w * h;
    } end function area
} end namespace shapes
```

`if`, loops, `switch`, `enum` and lambdas don't use `end`.

**Keyword aliases.** Many keywords have alternative spellings that mean exactly the same thing:

| Keyword | Also written |
|---|---|
| `array` | `arr` |
| `auto` | `automatic` |
| `bool` | `boolean` |
| `char` | `character` |
| `const` | `constant` |
| `string` | `str` |
| `text` | `txt` |
| `float` | `dec`, `floater` |
| `var` (dynamic) | `variable`, `let`, `def`, `define`, `any` |
| `true` / `false` | `TRUE` / `FALSE`, `True` / `False` |
| `infinity` | `inf` |
| `inherits` | `inherit`, `extends`, `from` (in a class heading) |
| `sizeof`, `alignof`, `countof`, `typeof`, `typeid` | `size_of`, `align_of`, `count_of`, `type_of`, `type_id` |
| `alignas`, `bit_cast`, `thread_local`, `hoist` | `align_as`, `bitcast`, `threadlocal`, `hoisted` |
| `nodiscard`, `discard_nodiscard` | `no_discard`, `discard_no_discard` |

`integer`, `double` and `decimal` look like aliases but are wider types; see [Numbers](#numbers).

**Reserved words.** Keywords can't be used as variable, parameter, field or type names. The ones most likely to clash with a name you'd want are `in`, `is`, `as`, `local`, `text`, `arr`, `inf`, `nan`, `undefined`, `special`, `from`, `hidden` and `self`.

**Keywords as function and method names.** Where a keyword can't mean anything else, it can still name a function or method:
- Any keyword works as a member name after `.` and `->`: `list.end()`, `range.in(x)`, `p->from()`.
- These keywords can also name functions and methods, and be called on their own (`end()`, `in(3)`) or after `::` (`Shape::from(...)`): `end`, `in`, `is`, `as`, `from`, `then`, `down`, `inherits`, `extends`, `implicit`, `explicit`, `override`, `abstract`, `fallthrough`, `repeat`, `hoist`, `hidden`, `local`, `global`, `export`, `include`, `module`, `mutable`, `lazy`, `memo` (or `memoize`), `friend`, `virtual`, `concept`, `async`, `infinity` and `nan`. A name like that is only taken as a function when it is followed by `(`, so `repeat;` and `x is int` keep their usual meaning.

```walnut
class Range {
public:
    int: lo = 1;
    int: hi = 5;
    function in(int: x) const -> bool {
        return x >= lo && x < hi;
    } end function in
    function end() const -> int {
        return hi;
    } end function end
    function last() const -> int {
        return end() - 1;
    } end function last
} end class Range

function main() -> int {
    Range: r;
    bool: inside = r.in(3);
    int: top = r.last();
    return 0;
} end function main
```

Here `inside` is `true` and `top` is `4`.

## Types

### Numbers

Every number type has a fixed width. You pick the width with `short` and `long`: each one moves the type one step narrower or wider, and you can use up to two of them.

| Integer type | Bits | Float type | Bits |
|---|---|---|---|
| `short short int` | 8 | `short short float` | 32 |
| `short int` (or `short`) | 16 | `short float` | 64 |
| `int` | 32 | `float` | 128 |
| `long int` (or `long`) | 64 | `long float` | 256 |
| `long long int` (or `long long`) | 128 | `long long float` | 512 |
| `short integer` | 256 | `double` | 512 |
| `integer` | 512 | `long double` | 1024 |
| `long integer` | 1024 | `long long double` | 2048 |
| `long long integer` | 2048 | | |

The wide spellings start higher:
- `integer` is 4 steps above `int` (`short short integer` is 128 bits).
- `double` and `decimal` are 2 steps above `float` (`short double` is 256 bits).

The 64-bit `short float` and the 32-bit `short short float` have the same total size as C's `double` and `float`, but they aren't the same format. Fizmo floats don't use the IEEE layout, so each one has one more bit of precision than its C counterpart.

**Printing floats.** A float is printed with at most the digits its type always keeps, `std::traits::float_digits10<T>`: 7 for `short short float`, 16 for `short float`, 34 for `float` and 71 for `long float`. Trailing zeros are left out. So `0.1 + 0.2` prints `0.3`, even though the stored value is a tiny bit more than 0.3, because neither 0.1 nor 0.2 can be stored exactly in binary. Short values that fit print exactly, so `2.5` is `2.5`. To see every digit, set a precision, such as `std::io::cout << std::io::setprecision(std::traits::float_max_digits10<float>)`, which shows `0.300000000000000000000000000000000039`.

**Unsigned.** Any number type can be `unsigned`. The word goes first: `unsigned int`, `unsigned long int`, `unsigned float`. A bare `unsigned` means `unsigned int`.

**Unsigned floats** can't hold a negative value. A result that would be negative becomes 0.

```walnut
function main() -> int {
    unsigned float: price = 2.5;
    unsigned float: change = 1.0;
    change = change - price;
    return 0;
} end function main
```

Here `change` ends up as `0`.

**Infinity and other special values.** Every integer and float type can also hold `inf`, `-inf`, `nan`, `undefined` and `indeterminate`; see [Special values](#special-values).

### Hardware numbers

Walnut's own numbers are Fizmo's exact multiprecision numbers: every width is the same on every platform, and integers can hold `inf`, `nan`, `undefined` and `indeterminate`. Integers use Fizmo's full width: the bits all hold the magnitude and the sign is kept separately, so an `int` goes from -4294967295 to 4294967295 and a `long int` from -18446744073709551615 to 18446744073709551615. That exactness costs some time. The hardware types are the processor's own numbers instead: they become C++'s `float`, `double`, `int32_t`, `uint8_t` and so on in the generated code, so arithmetic on them runs at full hardware speed. Use them for code that does a lot of number crunching and doesn't need Walnut's exact formats or special values: games, graphics, physics, noise, pixel and voxel data. They come with `core`, so they need no `import`.

| Type | C++ type | Bits | Same width as |
|---|---|---|---|
| `std::hardware_float` | `float` | 32 | `short short float` |
| `std::hardware_double` | `double` | 64 | `short float` |
| `std::hardware_int8`, `std::hardware_uint8` | `int8_t`, `uint8_t` | 8 | `short short int` |
| `std::hardware_int16`, `std::hardware_uint16` | `int16_t`, `uint16_t` | 16 | `short int` |
| `std::hardware_int32`, `std::hardware_uint32` | `int32_t`, `uint32_t` | 32 | `int` |
| `std::hardware_int64`, `std::hardware_uint64` | `int64_t`, `uint64_t` | 64 | `long int` |
| `std::hardware_int`, `std::hardware_uint` | `int32_t`, `uint32_t` | 32 | other names for `std::hardware_int32` and `std::hardware_uint32` |

```walnut
function lerp(std::hardware_float: a, std::hardware_float: b, std::hardware_float: t) -> std::hardware_float {
    return a + (b - a) * t;
} end function lerp

function main() -> int {
    std::hardware_float: half = lerp(0.0, 1.0, 0.5);
    std::hardware_double: area = 3.25 * 2.0;
    short float: exact = area;
    std::hardware_float: back = static_cast<std::hardware_float>(exact);
    std::hardware_int: total = 0;
    for (std::hardware_int: i = 0; i < 10; ++i) {
        total += i * 2;
    }
    std::hardware_uint8: level = 250;
    level += 10;
    bool: fast = std::traits::is_hardware<std::hardware_float>;
    return 0;
} end function main
```

Here `half` is `0.5`, `area` is `6.5`, `exact` is the same value as a `short float`, `total` is `90`, `level` wrapped around to `4`, and `fast` is `true`.

**What they share**
- **Literals** take the hardware type, as they do for any number type: `std::hardware_float: x = 1.5;` and `std::hardware_int: n = 10;`, and in `x * 0.5` or `n + 1` the literal takes the hardware type too, so the whole expression stays in hardware. A constant that doesn't fit is an error, as for the other number types. In a comparison such as `x < 4.0` or `i < 512`, a literal the hardware type holds exactly is compared as that type; a float literal it can't hold exactly, such as `0.1`, is compared at full precision so the answer stays exact.
- **Implicit conversions** only go where nothing is lost:
  - a hardware type to a wider or equal hardware type of the same kind and signedness (`std::hardware_int16` to `std::hardware_int64`, `std::hardware_float` to `std::hardware_double`);
  - a hardware type to a Walnut type at least as wide (`std::hardware_int32` to `int` or `long int`, `std::hardware_float` to `short short float` and wider);
  - a Walnut type to a strictly wider hardware type (`int` to `std::hardware_int64`, `short short float` to `std::hardware_double`). The same width needs a cast, because the Walnut value might be a special value or, for floats, has one more bit;
  - integers to floats whose values all fit (up to 24 bits for `std::hardware_float` and 53 for `std::hardware_double`).

  Everything else, such as signed to unsigned, `int` to `std::hardware_int32`, or a float to an integer, needs `static_cast`.
- **Mixing** a hardware type with a Walnut type gives a Walnut type wide enough for both (a float if either one is a float). Mixing two hardware types gives the wider; at the same width, signed and unsigned give the unsigned one, as in C++, and an integer with a float gives the float. `std::traits::common_type` follows the same rules.
- **Overloads.** A conversion that stays among hardware types, or among Walnut types, is a better match than one that crosses between them. So a function with both a `long int` and a `std::hardware_int64` overload gets the `long int` one for an `int` argument and the `std::hardware_int64` one for a `std::hardware_int32` argument. The containers in `collections` use this for fast indexing with hardware integers.
- **C and C++** see them as their C++ types, so they pass to `extern "C"` and `extern "C++"` functions without any conversion.
- Printing, `${}` interpolation and `.to_string()` work as for the other numbers, and so do `var`, the containers and the `std::traits` traits.
- `std::traits::is_hardware<T>` is `true` for all of them; `is_hardware_int<T>` and `is_hardware_float<T>` pick out the integers and the floats. `integer_rank`, `float_rank`, `integer_bits`, `float_bits` and `common_type` all work on them. They are type aliases for `__hardware(T)`, a built-in type operation that takes a Walnut type of the same width (`__hardware(short short float)`, `__hardware(unsigned int)` and so on).

**Hardware floats**
- **Special values** follow IEEE 754, like C++: `inf` and `-inf` work, and `nan`, `undefined` and `indeterminate` all become NaN. Dividing by zero gives `inf` (or NaN for `0.0 / 0.0`) instead of `undefined`. `x is nan` and `x is inf` work; `x is undefined` and `x is indeterminate` are `false`.
- **They are always signed.** There is no `unsigned std::hardware_float`, and `std::traits::make_unsigned` on one is an error.
- **`std::math`** functions take them and give them back: the common ones (`sin`, `cos`, `sqrt`, `exp`, `ln`, `pow`, `floor`, `atan2`, ...) call C's own functions, and the rest are worked out with `short float` and converted back.
- Printing writes at most the digits the type always keeps (6 for `std::hardware_float`, 15 for `std::hardware_double`), the same way as Walnut floats; see [Numbers](#numbers). `std::traits::float_bits` gives 32 or 64 and `float_mantissa_bits` gives C's 23 or 52 stored bits.

**Hardware integers**
- **Overflow wraps around** in two's complement, unlike Walnut's own integers (which become `inf`): `std::hardware_int8: x = 127; x++;` makes `x` `-128`. This is defined behavior, not C++'s undefined signed overflow, and it costs nothing. In [safe code](#safe-code) overflow stops the program instead, as it does for Walnut integers.
- **No special values.** A hardware integer can't hold `inf`, `nan`, `undefined` or `indeterminate`: putting one in is a compile error, converting a Walnut integer that holds one stops the program with a runtime error, and `x is nan` is always `false`. Dividing or taking `%` by zero stops the program with a runtime error, since there's no `undefined` to give back. `std::traits::integer_traits<T>::has_special_values` is `false` for them.
- A shift by a negative amount or by at least the type's width stops the program, the same as for Walnut integers, and `>>` keeps the sign of signed values in two's complement (`-7 >> 1` is -4).
- Converting a Walnut integer that's out of a hardware integer's range gives the nearest value it can hold, as other casts do.
- Converting a float to a hardware integer cuts off the fraction, as `static_cast` does for Walnut integers; `nan`, infinity or a value outside the type's range stops the program.
- `std::traits::make_signed` and `make_unsigned` go between the signed and unsigned hardware types of the same width, `promote` and `demote` move between hardware widths (8 to 64 bits), `float_from_int` gives `std::hardware_float` (or `std::hardware_double` for 64 bits), and `int_from_float` gives the hardware integer of the same width.

### Number literals

| Form | Example |
|---|---|
| Decimal | `42`, `1_000_000`, `1'000'000` |
| Hexadecimal | `0xFF`, `0xFF_FF` |
| Octal | `0o17`, `0o7_55` |
| Binary | `0b1010`, `0b1010_1010` |
| Float | `2.5`, `5.`, `1e3`, `2.5E-2` |

**Digit separators.** `_` and `'` can sit between two digits anywhere in a number, and are ignored.

**Leading zeros.** A leading `0` doesn't make a number octal as it does in C: `017` is seventeen, and the compiler warns that it may have been meant as `0o17`.

**Types.** A plain integer literal gets the narrowest of `int`, `long int`, `long long int` and the wider types that can hold it. A plain float literal is a `short float` (64 bits); write `f` for a `float`, as in `2.5f`. When a plain float literal goes into a wider float, such as `float: x = 0.1;`, `take_float(0.1)` or `x * 0.1` with a `float` `x`, it becomes that type and keeps all of its precision, at compile time and at run time alike. Only a literal with nothing wider around it stays a `short float`: `auto: y = 0.1;` is a `short float`, and so is `0.1 + 0.2`, even when it's then stored in a `float`.

**Suffixes** choose a literal's type directly:

| Suffix | Meaning |
|---|---|
| `u` | Unsigned |
| `s`, `ss` | One or two steps narrower |
| `l`, `ll` | One or two steps wider |
| `i` | The `integer` family |
| `f` | The `float` family |
| `d` | The `double` family |

A suffix is built from up to three parts, in any order and in upper or lower case:
- `u`, at most once.
- Up to two `s` or up to two `l`, which can't be mixed.
- At most one family letter: `i`, `f` or `d`.

Without a family letter, an integer literal is in the `int` family and a floating-point literal is in the `float` family. The `s` and `l` steps then count from that family's type. The one exception is a floating-point literal with no step and no family letter (no suffix, or only `u`), which is a `short float`:

| Literal | Type |
|---|---|
| `5`, `5s`, `5ll` | `int`, `short int`, `long long int` |
| `5i`, `5si`, `5lli` | `integer`, `short integer`, `long long integer` |
| `2.5`, `2.5f`, `2.5s`, `2.5l` | `short float`, `float`, `short float`, `long float` |
| `2.5d`, `2.5sd`, `2.5lld` | `double`, `short double`, `long long double` |
| `7ULL` | `unsigned long long int` |
| `1.25u`, `1.25uf` | `unsigned short float`, `unsigned float` |

- `f` and `d` on an integer literal make it a floating-point value: `3f` is the `float` `3.0` and `2ld` is a `long double`.
- `i` only goes on integer literals; `2.5i` is an error.
- `f` and `d` can't go on hexadecimal or binary literals, because there they are digits: `0x1Fd` is the `int` `0x1FD`.

```walnut
function main() -> int {
    unsigned long long int: big = 7ULL;
    short short int: tiny = 100ss;
    short float: half = 0.5s;
    long int: mask = 0xFF_FFl;
    int: million = 1'000'000;
    return 0;
} end function main
```

**Checks**
- An integer that doesn't fit its suffix's type is a warning, and it becomes `inf`: `300ss` is `inf`, since a `short short int` holds -255 to 255.
- Negating an unsigned literal (`-5u`) is a warning, because an unsigned result below zero becomes 0.
- A float too small for its suffix's type is a warning, because it becomes 0.
- A float too large for its type is an error, because the type can't represent it (`1e400s`). So is an integer too large for every integer type.
- Suffixes are part of the language. They can't be overloaded, and you can't define new ones.

### Special values

Every integer and float type, signed or unsigned, can hold these values besides ordinary numbers:

| Value | Meaning | Examples |
|---|---|---|
| `inf` and `-inf` (also `infinity`) | Positive or negative infinity | `inf`, `inf * 2`, a float too large for its type |
| `nan` | A result that exists but isn't a real number (it would be complex) | `(-8.0) ** 0.5` |
| `undefined` | A result that doesn't exist | `1 / 0`, `7 % 0`, `0 ** -1` |
| `indeterminate` | A form whose value can't be decided | `0 / 0`, `inf - inf`, `0 * inf`, `0 ** 0`, `1 ** inf` |

```walnut
function average(int: total, int: count) -> int {
    if (count == 0) then {
        return undefined;
    }
    return total / count;
} end function average

function main() -> int {
    int: a = average(10, 0);
    bool: empty = a is undefined;
    float: f = a;
    long int: n = 5;
    n = n * inf;
    unsigned int: cap = inf;
    auto: x = nan;
    return 0;
} end function main
```

Here `a` is `undefined`, `empty` is `true`, `f` is `undefined`, `n` is `inf`, `cap` is `inf` and `x` is a `float` holding `nan`.

**Where they come from**
- The keywords `inf`, `nan`, `undefined` and `indeterminate`. On their own they take the type they go into, so `int: x = undefined;` needs no cast. `auto` and `var` make them a `float`.
- Arithmetic: dividing a non-zero number by zero gives `undefined`, for floats as well as integers (not `inf` as in C). `0 / 0` and the other indeterminate forms give `indeterminate`, and a result that would be complex gives `nan`.
- A float or integer that overflows becomes `inf` (or `-inf`). An unsigned integer that would go below zero becomes 0.

**Arithmetic with special values**
- They pass through: `undefined + 1` is `undefined`, `inf + 1` is `inf` and `-inf * 2` is `-inf`.
- When two different ones meet, `undefined` wins over `indeterminate`, which wins over `nan`.
- `x / inf` is `0` and `x % inf` is `x` for an ordinary `x`. `inf % x` is `undefined`.
- `&`, `|`, `^`, `~`, `<<` and `>>` on an integer holding a special value give `undefined`.
- Mixing a special value with a number gives the number's type: if `n` is a `long int`, `n + inf` is a `long int`.

**Comparisons**
- `nan`, `undefined` and `indeterminate` are unordered: `==`, `<`, `<=`, `>` and `>=` are `false` and `!=` is `true`, even when a value is compared with itself. Check for them with `is`.
- `inf` is greater than every number and `-inf` is less than every number. `inf == inf` is `true`.

**Checking with `is`.** `x is nan`, `x is undefined`, `x is indeterminate` and `x is inf` check which special value `x` holds. `x is inf` is true for both `inf` and `-inf`; use `x == -inf` to check the sign. These work on numbers, [special(T)](#specialt) values and `var` values.

**Unsigned types** have no `-inf`. Putting `-inf` into an unsigned type is a compile-time error when Walnut can see it; while the program runs it becomes `0`, the same way a negative unsigned float becomes `0`.

**Conversions** between number types keep the special value: a `float` holding `inf` cast to `int` is `inf`, and an `int` holding `nan` converted to `float` is `nan`.

**Constants.** Writing one of the keywords never warns. A constant expression that produces a special value by itself, such as `int: q = 10 / 0;`, is a warning, and `q` is `undefined`.

**Printing.** `inf` and `-inf` print as `∞` and `-∞`; the others print their names.

**Calling C and C++.** Passing an integer that holds a special value to a C or C++ integer parameter stops the program with a runtime error, because C integers can't hold them. A float passes `inf` as infinity and the other three as NaN.

### special(T)

Strings, characters, classes and other types that aren't numbers can't hold special values. `special(T)` holds either a `T` or one of the special values, so a function can return one when you allow it:

```walnut
function lookup(int: id) -> special(string) {
    if (id < 0) then {
        return undefined;
    }
    return "walnut";
} end function lookup

function main() -> int {
    special(string): name = lookup(-1);
    bool: missing = name is undefined;
    name = lookup(3);
    bool: found = name is string;
    string: s = name as string;
    return 0;
} end function main
```

Here `missing` is `true`, `found` is `true` and `s` is `"walnut"`.

- A `T` or a special value converts to `special(T)` implicitly.
- `is T` and `as T` work as they do on a [variant](#variants). `as T` stops the program with a runtime error when it holds a special value, so check with `is` first when you aren't sure.
- `is nan`, `is undefined`, `is indeterminate` and `is inf` check which special value it holds.
- `T` can't be a number type or `var`, because those already hold special values. It also can't be a reference, `void` or another `special(...)`.
- With no initializer, a `special(T)` holds a default `T`.

### Other types

| Type | What it holds |
|---|---|
| `bool` | `true` or `false` |
| `char` | One Unicode character (code point) |
| `string` | UTF-8 text |
| `text` | UTF-8 text. It works like `string`, but it is a separate type, so the two don't convert into each other implicitly |
| `auto` | Takes its type from the initializer |
| `var` | A dynamic value whose type can change at run time |
| `variant(T1, T2, ...)` | One value of one of the listed types; see [Variants](#variants) |
| `special(T)` | A `T` or one of the special values (`inf`, `nan`, `undefined`, `indeterminate`); see [special(T)](#specialt) |
| `void` | No value. Only used as a return type |

### Dynamic values

A `var` holds a value of any type, like a variable in JavaScript, and checks operations when the program runs. With `var`, the colon is optional.

```walnut
function main() -> int {
    var x = 5;
    var y = x + 2.5;
    x = "now a string";
    var twice = [](int: n) -> int { return n * 2; };
    var r = twice(21);
    return 0;
} end function main
```

Here `y` is `7.5`, `x` ends as `"now a string"`, and `r` is `42`.

**What a `var` can hold**
- Numbers, `bool`, `char`, strings and text, objects of any class, enums, pointers, fixed-size arrays, variants and generators.
- A function or lambda can be stored in a `var` when its parameters and result are types a `var` can hold. Calling it converts the arguments while the program runs.
- Assigning a `var` to a typed variable also converts while the program runs. It fails with a runtime error if the value doesn't fit (for example, an `int` into a `string`, or a `Point` into a `Color`).
- Arithmetic, ordering and joining work on numbers, characters and strings. `==` works on any two values whose type has `==`; comparing two objects whose class has none is a runtime error.

**Objects in a `var`**

```walnut
class Point {
public:
    long int: x;
    long int: y;
} end class Point

function main() -> int {
    var p = Point{3, 4};
    if (p is Point) then {
        (p as Point).x = 10;
    }
    Point: copy = p;
    return 0;
} end function main
```

`p is Point` checks the exact type, and `p as Point` gives the object inside the `var` itself, so changing it changes the value the `var` holds. Assigning a `var` to a `Point` copies it out. A `var` holding an object prints as `<Point>` unless the type can be printed.

**How a `var` is stored**

A `var` is 16 bytes. Values of 8 bytes or less are kept inside it: `bool`, `char`, pointers, enums, small objects, and every integer whose value fits in 64 bits, whatever its declared width. Anything bigger (strings, floats, larger objects, and integers too big for 64 bits) is kept on the heap and freed when the `var` changes or goes away. Integer arithmetic between two `var`s that both fit in 64 bits runs on 64-bit numbers and only moves to wider ones when the result doesn't fit, so a `var` counter is as cheap as a plain one.

`x is int`, `x as int` and `x can int` check, read and convert what a `var` currently holds; see [Checking types with is, as and can](#checking-types-with-is-as-and-can).

## Variables

A declaration is the type, a colon, the name and an optional initializer:

```walnut
function main() -> int {
    int: count = 3;
    float: ratio = 0.5;
    string: name = "walnut";
    auto: total = count * 2;
    int: braced = {6};
    return 0;
} end function main
```

**Several at once.** One declaration can declare several variables of the same type, separated by commas. Each one gets its own initializer, or none:

```walnut
function main() -> int {
    int: a = 1, b = 2, c;
    string: first = "x", second;
    return 0;
} end function main
```

Here `c` is `0` and `second` is `""`. This works anywhere a declaration does: in a function, at file or namespace level, and for fields of a class. In the first part of a `for` loop, `,` still separates the loop's parts, so declare one variable there.

**Initializing with `(...)` and `{...}`.** Instead of `= value`, the values can follow the name in parentheses or braces:

```walnut
class Box {
public:
    int: v;
    string: s;
    constructor(int: x, string: y) : v = x, s = y { }
} end class Box

struct Point {
    int: x;
    int: y;
} end struct Point

function main() -> int {
    Box: a(1, "one");
    Box: b{2, "two"};
    Point: p{3, 4};
    int: n(5), m{6};
    array[] int: nums{1, 2, 3};
    return 0;
} end function main
```

Here `a.v` is `1`, `b.s` is `"two"`, `p.y` is `4`, `n` is `5`, `m` is `6` and `nums` has three elements.

- For a class with constructors, both forms call the constructor that matches the values, the same as `T: x = T(values)`.
- For a struct without constructors, the values fill its fields in order, as in `Point: p = Point{3, 4}`.
- For any other type there can be at most one value, and it is converted as with `=`. `int: n{}` and `int: n()` are zero.
- With `auto` or `var`, there must be exactly one value: `auto: x(5)` is an `int`.

**Rules**
- A variable with no initializer is zero: `0`, `0.0`, `""`, `false`.
- `auto` needs an initializer, and so does a reference.
- Declaring the same name twice in one scope is an error. An inner block may shadow an outer name.

**Global variables.** `::name` refers to the global `name` even when a local shadows it.

**Structured bindings** unpack an array or a struct:

```walnut
struct Point {
    int: x;
    int: y;
} end struct Point

function main() -> int {
    array[3] int: values = {7, 8, 9};
    auto: [a, b, c] = values;
    Point: p = Point{1, 2};
    auto: [px, py] = p;
    return 0;
} end function main
```

Here `a`, `b` and `c` are `7 8 9`, and `px` and `py` are `1 2`.

### Modifiers

Modifiers go before the type.

| Modifier | Meaning |
|---|---|
| `const` | Can't be assigned after initialization |
| `final` | The name can't be assigned again, but the value can still change through its methods and fields; see [Final variables](#final-variables) |
| `constexpr` | A compile-time constant; the initializer must be constant |
| `constinit` | Initialized at compile time; needs `static` or `thread_local` |
| `static` | One copy that lives for the whole program (a local keeps its value between calls) |
| `thread_local` | One copy per thread |
| `volatile` | Every read and write really happens; the compiler doesn't optimize them away |
| `inline` | Allowed to be defined in several files |
| `extern` | Declared here, defined in another file (see [Linking between files](#linking-between-files)) |
| `mutable` | A class field that can change inside `const` methods |
| `lazy` | A variable or field computed from its initializer the first time it is read; see [Lazy variables](#lazy-variables) and [Lazy fields](#lazy-fields) |
| `hoist` | A variable that can be used before its declaration line; see [Declaration order](#declaration-order) |
| `alignas(N)` | Places the variable at an address that is a multiple of `N` bytes; see [Alignment](#alignment) |
| `global`, `local`, `hidden` | Visibility; see [Visibility](#visibility) |

Walnut rejects combinations that contradict each other:
- `const` with `mutable`
- `static` with `extern`
- `constexpr` with `constinit`, `volatile`, `mutable`, `thread_local` or `extern`
- `inline` with `extern`, `mutable`, `volatile`, `thread_local` or `constinit`
- `mutable` with `static`, `thread_local` or `extern`
- `lazy` with `const`, `constexpr`, `constinit`, `extern`, `inline`, `thread_local`, `mutable` or `volatile` (`static lazy` is allowed on variables inside functions)
- more than one of `global`, `local` and `hidden`

```walnut
function next_id() -> int {
    static int: counter = 0;
    ++counter;
    return counter;
} end function next_id

function main() -> int {
    int: first = next_id();
    int: second = next_id();
    constexpr int: size = 4;
    hoisted int: later = 5;
    return 0;
} end function main
```

Here `first` is `1` and `second` is `2`: the `static` counter keeps its value between calls.

### Final variables

`final` stops a name from being assigned again while leaving the value free to change, like `const` in JavaScript or `final` in Java. `const` makes the whole value read-only, so only `const` methods can be called on it; `final` only rules out the assignment operators on the name itself: `=`, every compound assignment (`+=`, `-=`, `*=`, `<<=` and the rest), `++` and `--`.

```walnut
import module.collections

function main() -> int {
    final std::collections::Vector<int>: scores;
    scores.push_back(90);
    scores[0] = 95;
    scores = std::collections::Vector<int>();
    return 0;
} end function main
```

`push_back` and `scores[0] = 95` change the vector and are fine; the last line assigns `scores` itself and is an error. On a number, `char`, `bool` or pointer, `final` works like `const`, since assigning is the only way to change one.

- **Parameters** can be `final` too, by value or by reference. `final int: n` means the function can't reassign its own copy; `final Vector<int>&: items` means it can add to and change `items` but can't replace it with `items = other`.
- **The receiver** can be `final self&`: the method can change fields (`self.value += 1`) and call any method, but not `self = Counter()`. `final self` does the same for the method's own copy.
- **The type doesn't change.** A `final Vector<int>` is still a `Vector<int>`: `typeof`, templates, traits and overloads all see the plain type, so `push_back` picks the same overload it always does, and a copy of a `final` variable isn't `final`.
- **Moving out is allowed.** `std::move(scores)` leaves the name in place and only empties it, so it isn't an assignment.
- **It applies to the name.** A reference or pointer to the same object can still assign it, and so can a method like `swap`. `final` promises that this name is never assigned, not that the object can never be replaced.
- **Lambdas** that capture a `final` variable by reference can't assign it either.
- `final` with `const`, `constexpr` or `constinit` (or `final const self&`) is a warning, because the value is already constant. A `final` counter in a `for` loop is a warning, because the loop can't step it. `final` on a class field, a function, a class or an enum is an error; use `const` for a field that never changes.

### Visibility

Visibility controls whether other files can see a top-level or namespace-level declaration.

| Visibility | Same file | Imported into another file | `extern` from another file |
|---|---|---|---|
| `global` (the default) | yes | yes | yes |
| `local` | yes | no | yes |
| `hidden` | yes | no | no |

A `hidden` declaration inside a namespace can only be used inside that namespace (and the namespaces nested in it). A `hidden namespace detail` is the usual place for helpers that the rest of a library needs but its users don't.

Autocomplete (`walnut complete`, which editors use) only suggests names that can be used where you're typing, so `hidden` and `local` names stay out of the list everywhere else. The library's own helpers, such as each module's `detail` namespace, are `hidden` for this reason: typing `std::collections::` doesn't offer them. Names brought in with `using namespace` are suggested too.

A C++ class declared in an `extern "C++"` block can be `hidden` as well (`hidden class Api as "my_native::api" { ... }`).

Inside a class, use `public`, `private` and `protected` instead. Visibility words can't be used inside functions.

### Alignment

`alignas(N)` places a variable, field, array or struct at an address that is a multiple of `N` bytes. `N` must be a power of two, written as a number, a constant, or a type (`alignas(double)` means "aligned like a `double`"). It can't be weaker than the alignment the type already needs.

```walnut
struct alignas(16) Vec4 {
    float: x;
} end struct Vec4

constexpr int: CACHE_LINE = 64;
alignas(CACHE_LINE) int: shared = 0;

function main() -> int {
    alignas(8) int: local_value = 5;
    array alignas(16) [4] int: lanes = {1, 2, 3, 4};
    return 0;
} end function main
```

Here `alignof(Vec4)` is `16`. On an array, `alignas` goes right after `array`, because it aligns the whole array.

### Declaration order

Order matters for everything: variables, functions, classes, structs, enums, type aliases, concepts and namespaces can only be used below the line that declares them. Using a name too early is an error that says where it is declared:

```
Order Error on line 2: 'helper' is used before it is declared (line 5); move the function above this line, declare it first with a prototype ('function helper(...) -> T;'), or mark it 'hoist'
```

A few things are always in order on their own:
- A function can call itself, and a class can name itself inside its own body.
- Inside a class, fields and methods can use each other in any order.
- Something declared in another file (through `#include` or `import`) can be used anywhere after that line.

There are three ways to use something before its definition.

**Declare it first.** A prototype declares a function before its body, and `class Name;` declares a class before its definition. This is how two functions call each other:

```walnut
function is_even(unsigned int: n) -> bool;

function is_odd(unsigned int: n) -> bool {
    if (n == 0) then { return false; }
    return is_even(n - 1);
} end function is_odd

function is_even(unsigned int: n) -> bool {
    if (n == 0) then { return true; }
    return is_odd(n - 1);
} end function is_even

function main() -> int {
    return is_even(10) ? 0 : 1;
} end function main
```

**Mark it `hoist`.** A `hoist` declaration can be used anywhere in its scope, even above the line that declares it. It works on variables, functions, classes, structs, enums, variable templates, concepts (`hoist concept C = ...`) and type aliases (`hoist using Name = Type;`):

```walnut
function main() -> int {
    Settings: s;
    return scaled(s.size);
} end function main

hoist function scaled(int: x) -> int {
    return x * 2;
} end function scaled

hoist struct Settings {
    int: size = 4;
} end struct Settings
```

**Reopen a namespace.** A namespace counts as declared from its first block, so a later block of the same namespace can use what an earlier block declared. Names in a later block still can't be used above that block.

- Overloads follow the same rule: a call can only pick an overload declared above it. If only a later overload matches the arguments, the error says so.

### Lazy variables

`lazy` works on globals, namespace variables and variables inside functions too, the same way it does on [fields](#lazy-fields): the initializer runs the first time the variable is read, the result is kept, and `invalidate` throws it away so the next read runs the initializer again.

```walnut
import module.io

int: runs = 0;

function load_table() -> int {
    ++runs;
    return 42;
} end function load_table

lazy int: table = load_table();

function first_seen() -> int {
    static lazy int: value = load_table() + 1;
    return value;
} end function first_seen

function main() -> int {
    std::io::println(runs);
    std::io::println(table, " ", table, " ", runs);
    invalidate table;
    std::io::println(table, " ", runs);
    int: base = 10;
    lazy int: scaled = base * 3;
    base = 100;
    std::io::println(scaled);
    std::io::println(first_seen(), " ", first_seen(), " ", runs);
    return 0;
} end function main
```

This prints `0`, `42 42 1`, `42 2`, `300` and `43 43 3`. Nothing runs until `table` is first read, and `scaled` uses the value `base` has when `scaled` is first read, not when it was declared.

- A lazy global or namespace variable can be assigned and invalidated anywhere it can be used, so `public lazy` is only for fields. `invalidate ns::name;` works with a qualified name.
- `static lazy` inside a function is computed the first time any call reads it, and kept between calls. A plain `lazy` local is computed at most once each time its block runs.
- `lazy threadsafe` makes a lazy variable safe to read from several threads at once, as for fields.
- A lambda that captures a lazy local by reference reads the same variable. Capturing it by value works out its value first and copies the result.
- A lazy variable needs an initializer written as `= <expression>`, and can't be an array, a reference or a structured binding. A lazy global can't be `static`, since it's already computed only once.

## References and pointers

```walnut
struct Pair {
    int: x;
    int: y;
} end struct Pair

function main() -> int {
    int: a = 10;
    int&: r = a;
    r = 20;
    int*: p = &a;
    *p = *p + 1;
    int**: pp = &p;
    **pp = **pp * 2;

    Pair: s = Pair{1, 2};
    Pair*: ps = &s;
    ps->x = 5;
    (*ps).y = 6;

    int*: one = new int(7);
    int*: many = new int[3];
    many[0] = 1;
    delete one;
    delete[] many;
    return 0;
} end function main
```

At the end, `a` is `42` and `s` is `{5, 6}`.

**References**
- `T&` is a reference and `T&&` is an rvalue reference.
- A reference must be initialized.
- A non-const `int&` can't bind to a temporary. `const int&: r = 5;` is fine.

**Pointers**
- `T*` is a pointer and `T**` a pointer to a pointer. `&x` takes an address and `*p` dereferences.
- `->` reaches a member through a pointer; `.` does not dereference pointers.
- `p + n`, `p - q`, `p[i]`, `++` and `--` work like in C++.
- A pointer can be tested as a `bool`.
- `nullptr` is the null pointer.

**Const pointers**
- `const int*` points to a const `int`.
- `int const*` is a pointer that itself is const.

**`new` and `delete`.** `new T(args)` creates one object and `new T[n]` creates an array. Free them with `delete p` and `delete[] p`. A class can provide its own allocator; see [Custom allocation](#custom-allocation).

## Arrays

An array's size is part of its type: `array[N] T`. The size can be any constant expression.

```walnut
function main() -> int {
    array[3] int: zeros;
    arr[3] int: b = {4, 5, 6};
    array int: c[3] = {7, 8, 9};
    array[] int: d = {1, 2, 3, 4};
    array[...] string: words = {"x", "y"};
    array[2] array[3] int: grid = {{1, 2, 3}, {4, 5, 6}};
    int: total = 0;
    for (int: v in d) {
        total += v;
    }
    return 0;
} end function main
```

Here `b[1]` is `5`, `grid[1][2]` is `6`, `countof(d)` is `4`, `countof(grid)` is `2`, and `total` is `10`.

**Size**
- `[]` and `[...]` take their size from the initializer.
- A size that is only known at run time (a variable) is allowed too.

**Multiple dimensions** nest the keyword: `array[2] array[3] int`.

**Using arrays**
- Arrays copy with `=` and loop with `for (... in ...)`.
- `countof` gives the number of elements, and `sizeof` gives the size in bytes.

## Strings, text and characters

```walnut
function main() -> int {
    string: s = "abc";
    char: c = 'd';
    string: joined = s + "def" + c;
    s += "!";
    text: t = `back\`tick`;
    unsigned long int: letters = countof("héllo");
    string: seen = "";
    for (char: ch in "hé!") {
        seen = seen + ch + "|";
    }
    return 0;
} end function main
```

Here `joined` is `"abcdefd"`, `s` is `"abc!"`, `t` is ``"back`tick"``, `letters` is `5`, and `seen` is `"h|é|!|"`.

**Literals**
- `"..."` is a `string`, `` `...` `` is a `text` and `'x'` is a `char`. String and text literals may span lines.
- Escapes: `\n \t \r \a \b \f \v \e \0 \\ \' \" \? \` \$`, `\xHH`, `\uXXXX`, `\UXXXXXXXX` `\u{...}` and `\s{name}`.
- `\s{name}` is a character by name, so you don't need to look up its code: `'\s{alpha}'` is `'α'`, `"\s{Beta}"` is `"Β"`, and `` `x \s{le} \s{infin}` `` is `` `x ≤ ∞` ``. It works in `char`, `string` and `text` literals. The names are the HTML ones (the same as `&alpha;` in HTML, so `\s{rarr}` is `→`, `\s{copy}` is `©` and `\s{nbsp}` is a no-break space), plus some LaTeX ones HTML doesn't have, such as `\s{infty}`, `\s{neq}`, `\s{to}`, `\s{partial}`, `\s{exists}` and `\s{cdots}`. Names are case-sensitive: `\s{delta}` is `δ` and `\s{Delta}` is `Δ`. A misspelled name is an error that suggests the closest one.
- You can add your own names in a `walnut.bark` file next to your main `.wal` file or in any folder above it (the project's top folder is the usual place). Walnut uses the nearest one, and your names work alongside the built-in ones:

  ```
  names {
      a: alpha;        // another built-in name
      dg: "\u{B0}";    // a character in quotes, written directly or with an escape
      hrt: U+2665;     // a code (0x2665 works too)
      a2: a;           // another of your own names
  }
  ```

  A name uses letters, digits and `_`, can't be one of the built-in names, and stands for exactly one character. Mistakes in the file stop `check`, `build` and `run` with the line they're on. Canopy edits this file from Settings > Special Characters. `std::io::parse_string` and `parse_text` know only the built-in names, since the program running them has no project file.
- Source files are UTF-8, so literals can contain any character directly.

**Operations**
- `+` joins strings, text and characters in any order, and `+=` appends.
- `== != < > <= >=` compare strings, and compare `char`s by code point.
- A `char` plus or minus a whole number is another `char`: `'a' + 2` is `'c'`, and `c += 1` moves `c` to the next character. Two `char`s can also be subtracted; the result is a `char` holding the distance between them, so use `static_cast<int>(c) - static_cast<int>('0')` when you want the number.
- `countof(s)` gives the number of characters (code points), not bytes.
- `for (char: c in s)` walks through the characters.
- Any value can be turned into text with `${}` in a text literal (see [Text interpolation](#text-interpolation)) or with `.to_string()` and `.to_text()` (see [Methods on built-in values](#methods-on-built-in-values)). Reading a value out of a string is done with `std::io::parse_int`, `parse_float`, `parse_bool` and the other parse functions in the [io library](Documentation/Library/io.md#parsing-values), or with a stream such as `std::io::istringstream`.

### String views

`string_view` (or `strv`) looks at characters that a `string` or `text` owns, without copying them. It's the type to use for a parameter that only reads a string, because a `string`, a `text` and a string literal all convert to it for free.

```walnut
import module.io

function shout(string_view: s) -> string {
    return s.to_upper() + "!";
} end function shout

function main() -> int {
    string: name = "walnut";
    string_view: v = name;
    string: loud = shout(v);
    string: also = shout("tree");
    unsigned long int: n = countof(v);
    char: first = v[0];
    bool: same = v == "walnut";
    string: copy = v;
    std::io::println(loud, " ", also, " ", n, " ", first, " ", same, " ", copy);
    return 0;
} end function main
```

Here `loud` is `"WALNUT!"`, `also` is `"TREE!"`, `n` is `6`, `first` is `'w'`, `same` is `true` and `copy` is `"walnut"`.

- A `string_view` works like a read-only `string`: `countof`, `[...]` (to read), `for (char: c in v)`, the comparisons, `+` (which makes a new `string`) and the [built-in methods](#methods-on-built-in-values) such as `.length()`, `.find(...)` and `.substr(...)`. Methods that make new text, like `.substr(...)` and `.to_upper()`, give a `string`.
- It can't be changed: `v[0] = 'x'` and `v += "..."` are errors. Assigning another string to it with `=` makes it look at that string instead.
- A `string_view` converts back to a `string` by copying, so it can be passed wherever a `string` is wanted. It turns into `text` only with `static_cast<text>(...)`, and it's `std::traits::is_string_view<T>` that tells it apart.
- The string it looks at has to outlive it. Walnut reports the common mistakes: a `string_view` variable set from a temporary (`string_view: v = a + b;`), returning a view of a local variable or a by-value parameter, and making one out of a `var`. A view passed straight into a function call is always fine, since the temporary lasts until the call returns.
- The strings library's extra methods (`split`, `replace` and the rest) take `string` and `text`; write `static_cast<string>(v).split(",")` for a view.

### Text interpolation

A `text` literal (written with backticks) can hold `${expression}`. The expression is evaluated, turned into text, and put in its place, the same way JavaScript template literals work. This is what makes `text` different from `string`: a `"..."` string literal never interpolates.

```walnut
struct Temp {
    int: degrees = 21;
    operator(string) function() const {
        return "warm";
    }
} end struct Temp

function main() -> int {
    int: n = 5;
    float: half = 2.5;
    string: who = "walnut";
    Temp: t;
    text: a = `n=${n}, half=${half}, sum=${n + half}, who=${who}`;
    text: b = `today is ${t}, and ${`nested ${n * 2}`}`;
    text: c = `cost: \${n} and \$5`;
    return 0;
} end function main
```

Here `a` is `` `n=5, half=2.5, sum=7.5, who=walnut` ``, `b` is `` `today is warm, and nested 10` `` and `c` is `` `cost: ${n} and $5` ``.

- `${...}` takes any expression, including calls, operators, string literals with braces in them and other text literals with their own `${}`.
- Numbers, `bool`, `char`, `string`, `text`, enums (as their number), `var` values, [special values](#special-values) and `special(T)` values can all be interpolated. A float is written the way printing writes it (see [Numbers](#numbers)), switching to scientific notation for very large or very small values (`1e+30`).
- A class or struct can be interpolated when it has a conversion operator to `string` or `text`. Any other type is an error.
- `\$` writes a `$` without starting an interpolation, so `` `\${x}` `` is the five characters `${x}`. A `$` that isn't followed by `{` doesn't need the backslash.
- The result is always `text`. Use `static_cast<string>(...)` to get a `string`.

### Methods on built-in values

Built-in types have methods, called with `.` like the methods of a class. They work on variables, on any other expression (`"abc".length()`), and through pointers with `->`.

```walnut
function main() -> int {
    string: x = "fvfbkvh";
    text: padded = `  Héllo  `;
    array[4] int: nums = {3, 1, 4, 1};
    int: n = 42;
    unsigned long int: chars = x.length();
    unsigned long int: bytes = padded.sizeof();
    string: middle = x.substr(1, 3);
    int: at = x.find("bk");
    bool: has = x.contains('h');
    text: clean = padded.trim().to_upper();
    bool: found = nums.contains(4);
    int: where = nums.find(1);
    string: shown = n.to_string() + "!";
    unsigned long int: width = n.sizeof();
    return 0;
} end function main
```

Here `chars` is `7`, `bytes` is `10` (`é` takes two bytes), `middle` is `"vfb"`, `at` is `3`, `has` is `true`, `clean` is `` `HÉLLO` ``, `found` is `true`, `where` is `1`, `shown` is `"42!"` and `width` is `4`.

Strings and characters get many more methods from the [strings library](Documentation/Library/strings.md): with `import module.strings`, every function in `std::strings` whose first parameter is a string (or a `char`) can also be called as a method, so `line.split(",")` is `std::strings::split(line, ",")` and `c.is_digit()` is `std::strings::is_digit(c)`. The methods in the tables below always come first.

**Every value**

| Method | Result |
|---|---|
| `sizeof()` | The size in bytes, as an `unsigned long int`. For a `string` or `text` it is the number of bytes the characters take, and for an array whose size is only known at run time it is the element size times the count |
| `alignof()` | The alignment in bytes |
| `to_string()`, `to_text()` | The value as a `string` or `text`, written the same way as [text interpolation](#text-interpolation) writes it. Not available on classes and structs |
| `countof()` | The same as `countof(x)`: elements of an array, characters of a string, or enumerators of an enum |

**Enums**

| Method | Result |
|---|---|
| `name()` | The enumerator's name as a `string_view`, such as `"Green"` for `Color::Green`. A value that is no enumerator, such as two flags put together with `\|`, gives `""` |

**`string` and `text`.** Positions and counts are in characters (code points), not bytes. Methods that give back a string give back the same type they were called on.

| Method | Result |
|---|---|
| `length()` | The number of characters |
| `size()` | The number of bytes |
| `empty()` | `true` if there are no characters |
| `substr(start)`, `substr(start, count)` | The characters from `start` to the end, or `count` characters from `start`. A `start` past the end is an error at run time; a `count` past the end stops at the end |
| `find(needle)` | The position of the first match, or `undefined` if there isn't one (see [Special values](#special-values)) |
| `contains(needle)`, `starts_with(needle)`, `ends_with(needle)` | `bool` |
| `to_upper()`, `to_lower()` | A copy with letters changed. Latin, Greek and Cyrillic letters are converted |
| `trim()` | A copy without spaces, tabs and line breaks at either end |

A needle can be a `string`, a `text` or a `char`.

**Arrays**

| Method | Result |
|---|---|
| `length()`, `size()` | The number of elements |
| `empty()` | `true` if there are no elements |
| `find(value)` | The position of the first element equal to `value`, or `undefined` |
| `contains(value)` | `bool` |

- These methods are part of the language, so they don't need an `import`.
- `sizeof`, `alignof` and `countof` are keywords, but they are allowed as method names after `.` and `->`.
- A class or struct can use `.sizeof()` and `.alignof()` too. Its other methods are its own.
- A method that doesn't exist for a type is an error, such as `n.length()` on an `int`.
- `sizeof()`, `alignof()`, `countof()`, `length()` and `size()` give an `unsigned long int`, since none of them can be negative. `find()` gives a `long int` because it can be `undefined`.

## Enums, aliases, variants and unions

### Enums

```walnut
enum Color { Red, Green = 5, Blue }
enum Flags : unsigned short int { Read = 1, Write = 2, Exec = 4 }

function main() -> int {
    Color: c = Color::Green;
    int: blue = static_cast<int>(Color::Blue);
    Flags: f = Flags::Read | Flags::Exec;
    f |= Flags::Write;
    bool: can_write = (f & Flags::Write) == Flags::Write;
    return 0;
} end function main
```

Here `blue` is `6`, `countof(Color)` is `3`, `f` holds `7`, and `can_write` is `true`.

- Enumerators are always reached through the enum's name, as in `Color::Blue`.
- `: type` sets the underlying type, which has to be an unsigned integer type: Walnut's (`unsigned short short int` up to `unsigned long long integer`, 8 to 2048 bits) or a hardware one (`std::hardware_uint8` to `std::hardware_uint64`). The default is `unsigned int`. A signed type is an error.
- Enumerators can't be negative, and each has to fit in the underlying type, so `enum E : unsigned short short int { A = 300 }` is an error. An enumerator without `= value` is one more than the one before it.
- An enum whose underlying type has 64 bits or fewer is stored as a plain C++ enum of that size. A wider one (`unsigned long long int` and up) keeps its full value, so `enum Huge : unsigned long long int { A = 100000000000000000000000 }` works.
- `countof(E)` is the number of enumerators.
- An enum and an integer don't convert into each other implicitly; use `static_cast`.
- Enums compare with `==` and `<`.
- `|`, `&`, `^` and `~` work on two values of the same enum and give that enum, so enums work as flag sets. Mixing an enum with an integer needs a cast.
- `c.name()` gives the enumerator's name, so `Color::Green.name()` is `"Green"`. `to_string()` and printing still give the number.
- `std::traits::enum_min<E>` and `std::traits::enum_max<E>` are the smallest and largest enumerator values, in the enum's underlying type. `std::traits::enum_bits<E>` uses each value as a bit position and gives an `unsigned long long integer`, so it needs every value to be below 2048.
- [`std::Flags<E>`](Documentation/Library/core.md#stdflags) keeps a set of an enum's values as bits, with `set`, `toggle`, `is_on`, `has_any` and the rest, so the enumerators can stay `0, 1, 2, ...` instead of powers of two.

### Type aliases

```walnut
typedef int: Meters;
using Name = string;
using Row = array[3] int;

function main() -> int {
    Meters: m = 5;
    Name: n = "walnut";
    Row: r = {1, 2, 3};
    return 0;
} end function main
```

### Giving other things another name

`using X = name;` works for anything with a name, not just types. `X` is another name for it, decided while compiling: nothing is copied and nothing exists at runtime.

```walnut
import module.math
import module.collections

namespace counts {
    int: total = 0;
    constexpr int: limit = 10;
} end namespace counts

enum Color { Red, Green }

template <typename T>
concept Small = sizeof(T) < 4

using asec = std::math::arcsec;
using total = counts::total;
using limit = counts::limit;
using Go = Color::Green;
using Tiny = Small;
using m = std::math;
using Vec = std::collections::Vector;

template <typename T>
    requires Tiny<T>
function halve(T: x) -> T { return x / 2; } end function halve

function main() -> int {
    float: angle = asec(2.0);
    total = total + 1;
    static_assert(limit == 10, "an alias of a constant is still a constant");
    Vec<int>: v;
    v.push_back(halve(static_cast<short int>(m::floor(8.0))));
    return (Go == Color::Green && counts::total == 1 && v[0] == 4 && angle > 1.0) ? 0 : 1;
} end function main
```

- **Functions:** the alias is the whole overload set, templates included, so `asec(2)`, `asec(2.0)` and `asec` of a complex number all work.
- **Variables:** the alias is the variable itself, not a copy or a reference. Changing `total` changes `counts::total`, and an alias of a constant can be used where a constant is needed.
- **Enum values, concepts and namespaces:** the alias works everywhere the original does. `using m = std::math;` is the same as `namespace m = std::math;`.
- **Class templates:** written without arguments, the alias takes them later: `Vec<int>`.
- **Errors:** they show both names, as in `constraints not satisfied for 'asec' (another name for 'std::math::arcsec')`.

The rules:
- Only a name goes on the right. `using two = 1 + 1;` is an error; give a value a name with `constexpr auto: two = 1 + 1;` instead.
- A function, variable or other non-type is named as a whole: no template arguments, and no `*`, `&` or `const`.
- An alias inside a class follows `public:` and `private:` like any member. A private alias can only be used inside the class, even when what it names is public.
- An alias can't share its name with anything else in the same scope. `using f = g;` followed by your own `function f(...)` is an error, rather than one overload set mixing both.
- An alias of an alias is fine: it ends up at the original.

### Variants

`variant(T1, T2, ...)` holds one value of one of the listed types at a time.
- Assigning a value picks the alternative of exactly that type, or the only alternative the value converts to.
- `v is T` tells which type it holds right now, and `v as T` gives that value, converted to `T` if it holds another type that converts to `T`.
- `as` stops the program with a runtime error when the value it holds can't become a `T`, so check with `can` (or `is`, for the exact type) first when you aren't sure. See [Checking types with is, as and can](#checking-types-with-is-as-and-can) for when `as` can be assigned to.

```walnut
function main() -> int {
    variant(int, string): v = 5;
    bool: holds_int = v is int;
    v as int = 9;
    int: n = v as int;
    v = "hello";
    bool: holds_string = v is string;
    string: s = v as string;
    return 0;
} end function main
```

Here `holds_int` is `true`, `n` is `9`, `holds_string` is `true` and `s` is `"hello"`.

A variant with no initializer holds the default value of its first type.

### Unions

A `union` is like a struct whose members all share the same storage, so only one of them holds a value at a time. Writing one member replaces the others, and its size is the size of its largest member.

```walnut
union Number {
    int: whole;
    float: real;
} end union Number

struct Tagged {
    bool: is_whole;
    Number: value;
} end struct Tagged

function main() -> int {
    Number: n;
    n.whole = 42;
    n.real = 1.5;
    Tagged: t;
    t.is_whole = true;
    t.value.whole = 9;
    return 0;
} end function main
```

At the end `n.real` is `1.5` (the `whole` it held before is gone), and `t.value.whole` is `9`.

**Union rules**
- Members must be plain values: numbers, `bool`, `char`, pointers, enums, fixed-size arrays of those, and structs made only of those. A `string`, a `var`, or a class with its own destructor or copy operations can't be a union member.
- At most one member can have a default value. That member is the one that holds a value when the union is created. Without one, the first member does.
- A union constructor can initialize only one member.
- Unions can't inherit or be inherited from.
- Unions have no generated `==`, because Walnut can't know which member is current. Keep track of that yourself, as `Tagged` does above, or use a [variant](#variants).

## Operators

From lowest to highest precedence:

| Operators | Notes |
|---|---|
| `= += -= *= /= %= **= &= \|= ^= <<= >>=` | Assignment, right to left; `a = b = 5` works |
| `? :`, `??` | Conditional, and [`??`](#missing-values-and-errors) for a fallback; both right to left |
| `\|\|` | Logical or |
| `&&` | Logical and |
| `\|` | Bitwise or |
| `^` | Bitwise xor |
| `&` | Bitwise and |
| `== !=` | Also written `===` and `!==` |
| `< <= > >=`, `in`, `not in`, `has`, `is`, `as`, `can` | Comparison, [membership](#in-and-not-in) and [type checks](#checking-types-with-is-as-and-can) |
| `<< >>` | Shifts |
| `+ -` | |
| `* / %` | |
| `**` | Power, right to left |
| `- + ! ~ * & ++ --` | Prefix |
| `++ -- [] () . -> :: ?. ?` | Postfix, member access, scope, [slices](#slices) (`v[a:b]`) and [missing values](#missing-values-and-errors) (`?.` and `?`) |

```walnut
function main() -> int {
    int: a = 17;
    int: b = 5;
    int: quotient = a / b;
    int: remainder = a % b;
    int: power = a ** 2;
    int: mixed = 2 + 3 * 4 ** 2;
    int: tower = 2 ** 3 ** 2;
    int: bits = (a & b) | (a ^ b);
    int: i = 0;
    int: before = i++;
    int: after = ++i;
    return 0;
} end function main
```

Here `quotient` is `3`, `remainder` is `2`, `power` is `289`, `mixed` is `50`, `tower` is `512`, `bits` is `21`, `before` is `0` and `after` is `2`.

**Integer arithmetic**
- Integers are sign and magnitude, not two's complement: an `int` holds -4294967295 to 4294967295, every bit going to the magnitude.
- Overflow becomes `inf` or `-inf`: `int` 4294967295 + 1 is `inf`. An unsigned result below zero becomes 0, so `unsigned int` 0 - 1 is 0. With [`--check-overflow`](#safety-checks) or in [safe code](#safe-code), both stop the program instead.
- Division truncates toward zero (`-7 / 2` is -3), and so does `>>`, which shifts the magnitude and keeps the sign (`-7 >> 1` is -3). `<<` that pushes bits out of the magnitude overflows to `inf`.
- `&`, `|` and `^` work on the magnitudes, and on the signs as one more bit: `-5 & 3` is 1 and `-5 | 3` is -7. `~` flips every magnitude bit and keeps the sign, so `~0` is 4294967295 for an `int` and `~~x` is always `x` (except that `~` of the largest magnitude is 0, which has no sign).

Integer division or `%` by zero doesn't stop the program: it gives `undefined` (or `indeterminate` for `0 / 0`). See [Special values](#special-values).

**Mistakes the compiler can see.** When the numbers involved are known while compiling, these are compile errors, so the editor marks them before the program is built:
- a negative constant going into an unsigned type: `unsigned int: u = -1;` or passing `-1` to an `unsigned long int` parameter
- a constant that doesn't fit its type: `int: big = 4294967295 + 1;`, `short int: s = 60000s + 60000s;`
- an unsigned constant going below zero: `unsigned int: d = 3u - 5u;`
- a shift by a negative count, or by at least the number of bits in the left side's type, even when the left side isn't a constant: `x << 40` for an `int` `x` (cast `x` to a wider type first)
- integer division or `%` by a constant 0, even when the left side isn't a constant
- an index into a fixed-size array that is known to be out of range: `nums[5]` for an `array[4] int`
- a comparison of an unsigned variable that never changes its answer: `i >= 0` (always true, so a loop counting down with it never ends), `i < 0`, or `i == -1` (use `std::npos`)

**Runtime errors.** These stop the program with a `walnut runtime error` message:
- a shift by a negative amount, or by at least the type's width
- an integer other than 0, 1 and -1 raised to a negative power
- an integer holding a special value used as an array index, a count or a size, or passed to C or C++

**Which types each operator takes**
- `%` and the bitwise operators need integers. Bitwise operators also take two `bool`s, or two values of the same enum.
- `char` does arithmetic with another `char`, and `+` and `-` also take a `char` and a whole number (`'a' + 1`, `c - 3`, `2 + c`), giving a `char`.
- `&&`, `||` and `!` accept anything that can be tested as true or false: numbers, pointers, `bool`.

**Mixing number types** widens to the larger type: `int + float` is a `float`, and `int + long int` is a `long int`.

### in and not in

`x in items` is `true` when `items` holds a value equal to `x`, and `x not in items` (also written `x !in items`) is the opposite. `items` can be anything a [`for ... in` loop](#loops) can go through: an array, a string, a container from the [collections library](Documentation/Library/collections.md), or a brace list.

```walnut
import module.collections

function main() -> int {
    std::collections::Vector<int>: primes = {2, 3, 5, 7};
    std::collections::OrderedMap<string, int>: ages;
    ages["ann"] = 31;
    bool: a = 5 in primes;
    bool: b = 4 not in primes;
    bool: c = 'e' in "hello";
    bool: d = 9 in {1, 9, 25};
    bool: e = "ann" in ages;
    bool: f = "bob" in ages;
    return 0;
} end function main
```

Here `a`, `b`, `c`, `d` and `e` are `true`, and `f` is `false`.

- A container with a `contains` method uses it, so `in` on a set or a map is a quick lookup, and on a map it checks the keys.
- Anything else is searched from the start, comparing each element with `==`.
- `x in {1, 9, 25}` compares `x` with each value, which is shorter than a chain of `==` and `||`.
- `in` and `not in` sit with `<` and the other comparisons, so `a + 1 in items` means `(a + 1) in items`.
- `for (T: x in items)` is still a loop; `in` is only an operator outside a `for`'s parentheses.
- `items has x` is the same test written the other way round, and `items !has x` (or `items not has x`) is its opposite. `has` is only special between two values, so it can still be used as a name.

### Slices

`v[start:stop]` gives a copy of the elements of a `Vector`, `DynamicArray` or `SmallVector` from `start` up to, but not including, `stop`, the same as in Python. `v[start:stop:step]` takes every `step`th one.

```walnut
import module.collections

function main() -> int {
    std::collections::Vector<int>: v = {10, 20, 30, 40, 50};
    auto: middle = v[1:4];
    auto: tail = v[2:];
    auto: last_two = v[-2:];
    auto: every_other = v[::2];
    auto: backwards = v[::-1];
    auto: too_far = v[3:100];
    return 0;
} end function main
```

Here `middle` holds `20, 30, 40`, `tail` holds `30, 40, 50`, `last_two` holds `40, 50`, `every_other` holds `10, 30, 50`, `backwards` holds `50, 40, 30, 20, 10` and `too_far` holds `40, 50`.

- A slice is a new container of the same kind, so changing it doesn't change `v`.
- Any of the three parts can be left out. A missing `start` or `stop` means the beginning or the end (the other way round when `step` is negative), and a missing `step` is `1`.
- A negative `start` or `stop` counts from the end, so `-1` is the last element. A value past either end is moved back to that end instead of being an error.
- A `step` of `0` throws a `std::errors::collection_error`.
- When the step is a name rather than a number, put a space between the colons, as in `v[: :k]` or `v[1: :k]`, because `::k` would be read as a [qualified name](#namespaces).
- Only slices count from the end. A plain `v[-1]` is still an index out of range.
- A slice calls the container's `sliced(start, stop, step, has_start, has_stop)` method, which a class of your own can provide to support slices too.

### Missing values and errors

Three operators handle values that might be missing: an [`Optional`](Documentation/Library/optional.md), a pointer, or a smart pointer from the [memory library](Documentation/Library/memory.md). `?` also works with a [`Result`](Documentation/Library/optional.md#result), which holds either a value or an error. The `optional` library is always loaded, so none of this needs an `import`.

| Written | Gives |
|---|---|
| `a ?? b` | The value in `a`, or `b` when `a` is empty or `nullptr`. `b` is only worked out when it's needed |
| `a?.name`, `a?.method(...)` | The member when `a` has a value, or an empty result when it doesn't |
| `a?` | The value in `a`. When `a` is empty or holds an error, the function returns at once and passes that on |

```walnut
import module.memory

using std::optional::Optional;
using std::optional::Result;

struct Node {
    int: value;
    std::memory::SharedPtr<Node>: next;
} end struct Node

function find_name(int: id) -> Optional<string> {
    if (id == 1) then {
        return Optional<string>("ann");
    }
    return std::optional::none;
} end function find_name

function name_length(int: id) -> Optional<unsigned long int> {
    string: name = find_name(id)?;
    return Optional<unsigned long int>(countof(name));
} end function name_length

function parse_digit(char: c) -> Result<int, string> {
    if (c in "0123456789") then {
        return std::optional::ok(static_cast<int>(c) - static_cast<int>('0'));
    }
    return std::optional::error("not a digit: " + c.to_string());
} end function parse_digit

function two_digits(char: a, char: b) -> Result<int, string> {
    int: high = parse_digit(a)?;
    int: low = parse_digit(b)?;
    return std::optional::ok(high * 10 + low);
} end function two_digits

function main() -> int {
    string: shown = find_name(2) ?? "anonymous";
    Optional<unsigned long int>: size = find_name(1)?.length();
    auto: head = std::memory::make_shared<Node>();
    head->value = 1;
    int: second = head?.next?.value ?? -1;
    Optional<unsigned long int>: a = name_length(1);
    Optional<unsigned long int>: b = name_length(5);
    Result<int, string>: good = two_digits('4', '2');
    Result<int, string>: bad = two_digits('4', 'x');
    return 0;
} end function main
```

Here `shown` is `"anonymous"`, `size` holds `3`, `second` is `-1` because `head` has no `next`, `a` holds `3`, `b` is empty, `good` holds `42` and `bad` holds the error `"not a digit: x"`.

**`??`**
- With an `Optional<T>` on the left, the right side can be a `T`, giving a `T`, or another `Optional<T>`, giving an `Optional<T>`. So `a ?? b ?? 0` tries `a`, then `b`, then `0`.
- With a pointer or a `SharedPtr` on the left, the right side is another one of the same type.
- `??` sits with `? :` below `||`, and groups right to left.

**`?.`**
- When `a` has a value, `a?.x` is `a.x` for an `Optional` and `a->x` for a pointer or smart pointer.
- The result is an `Optional` of the member's type, which is empty when `a` was. When the member is already an `Optional`, a pointer or a smart pointer, the result is that type instead, empty or `nullptr` when `a` was. That is what lets `head?.next?.value` follow a chain: `head?.next` is a `SharedPtr<Node>`, not an `Optional` of one.
- Whatever follows the member (more `.x`, `(...)`, `[i]` or `->`) is part of the same step, so `a?.items[0]` doesn't index anything when `a` is empty.
- The member has to give a value: a method that returns `void` can't be called with `?.`.

**`?`**
- `x?` works on an `Optional` or a `Result`, in a function or lambda whose result type is written out and is an `Optional` or a `Result`. Using it anywhere else is a compile error that points at the `?`.
- In a function that returns an `Optional`, an empty `Optional` or a `Result` holding an error makes it return an empty `Optional`. In a function that returns a `Result`, a `Result` holding an error makes it return that same error. An empty `Optional` there throws a `std::errors::optional_error`, because there is no error to hand on.
- `?` has to end its part of the expression: it is followed by `;`, `)`, `]`, `}` or `,`. Write `(x?) + 1`, not `x? + 1`, which would read as the start of `? :`.
- It works by throwing a private exception that the function catches at its end, so a `catch (...)` around the `?` in the same function would catch it first.

## Conversions and casts

### Implicit conversions

Walnut converts implicitly only when nothing can be lost:
- a narrower integer to a wider one, or a narrower float to a wider one
- an integer to a float that can hold all of its values
- an unsigned float to a signed float
- a constant that fits, such as `short int: s = 3;` or `unsigned long int: n = 0;`. This also goes for arguments to functions, constructors and variadic parameters, so `Vector<short short float>: v = {1.5, 2.5};` and `Box(1.5)` for a `Box(short short float)` constructor work without casts
- a value into a `variant` that has a matching alternative
- a value into a `var`

Everything else needs a cast. That includes:
- narrowing (wider to narrower)
- float to integer
- signed to unsigned, for integers or floats: a negative value would be lost
- `char` ↔ `int`, `bool` ↔ `int`, `string` ↔ `text`

The error message names the cast to use, for example `static_cast<unsigned int>(...)`. A negative constant can't be made unsigned at all: `unsigned int: u = -1;` is an error that says `-1` is negative.

The standard library requires unsigned types. Every integer in it that can't be negative is unsigned: sizes, lengths, counts, capacities, indexes, ids, byte and bit counts, timeouts in milliseconds, colors, flags, months, days and hours, and the loop counters and other variables inside the library too. So `v.size()` is an `unsigned long int` and `v[i]` takes one. To pass a signed value, cast it yourself: `v[static_cast<unsigned long int>(i)]`. That cast is the point: a negative number can't reach a collection by accident.

**"Not found" is `std::npos`.** Functions that find a position, such as `find`, `find_last`, `binary_find`, `index_of`, `min_index` and `first_index`, return an `unsigned long int`, and `std::npos` (the largest `unsigned long int`, 18446744073709551615) when there is nothing to find. The same value means "none" or "no limit" elsewhere: a `timeout_ms` of `std::npos` waits forever, and a graph search gives `std::npos` as the parent of a node it never reached. Compare with it directly: `if (v.find(x) != std::npos)`. Comparing an unsigned value with `-1`, or testing `i >= 0` or `i < 0` on one, is a compile-time error, because the answer never changes.

**What stays signed, and why.** An integer is signed only when negative values are part of what it means:
- coordinates and offsets that can go past an edge: `x`, `y`, `dx`, `dy`, mouse positions and movement, window and monitor positions, where an image is drawn, tile coordinates, relative seek offsets
- the values in a calculation: `pow(x, n)` and a matrix `power(n)` (a negative power inverts), the Lambert W branch, unit dimension exponents (`m/s` is `s^-1`), `BigFloat` and symbolic numbers, numerators, an `IntField`'s value and range, radio button values, database integers
- charges and oxidation states in chemistry, and the magnetic quantum number `m`
- dates and times: years (there are years before 1), days since 1970, Unix times, durations, time offsets and `add_days(count)` and similar, which go back with a negative count; months, days, hours, minutes, seconds and other calendar fields are unsigned
- `range(start, stop, step)` and slices (`v[-2:]`), which count with any numbers and step backwards
- comparison results (`-1`, `0`, `1`), `min_exponent` and `min_exponent10` in `float_traits`, a font's descent, `z_order`, stream `sync()` results

A class converts to another type only through a [conversion operator](#conversion-operators). Its constructors are never used as implicit conversions.

### Casts

All casts are written `name<Type>(value)`.

| Cast | Use it for |
|---|---|
| `static_cast<T>(v)` | Number to number (narrowing, signed ↔ unsigned, float ↔ int), enum ↔ integer, `char` to integer, `string` ↔ `text`, base class to derived class, explicit conversion operators |

**Numbers never become `char` or `bool`.** No cast turns an integer (or any number) into a `char` or a `bool`, not even `static_cast` or `bit_cast`. A `char` only comes from a character literal or another `char` (including one moved by a whole number, as in `'a' + n`), and a `bool` from a comparison such as `x != 0`. Going the other way is allowed with a cast: `static_cast<int>(c)` gives a character's code point.
| `const_cast<T>(v)` | Removing (or adding) `const` or `volatile` through a pointer or reference |
| `dynamic_cast<T>(v)` | Converting a pointer or reference to a class with virtual functions into a derived class, checked while the program runs. A failed pointer cast gives `nullptr`. `as` does the same with an error instead |
| `reinterpret_cast<T>(v)` | Pointer ↔ pointer and pointer ↔ integer, reinterpreting the bits |
| `bit_cast<T>(v)` | Copying the exact bits of a value into another type of the same size |

```walnut
function bump(const int&: r) -> void {
    int&: w = const_cast<int&>(r);
    w = w + 1;
} end function bump

function main() -> int {
    int: n = 4;
    const int*: read_only = &n;
    int*: writable = const_cast<int*>(read_only);
    *writable = 9;
    bump(n);
    int: truncated = static_cast<int>(3.99);
    unsigned int: clamped = static_cast<unsigned int>(-5);
    short short int: small = static_cast<short short int>(1000);
    return 0;
} end function main
```

Here `n` ends as `10`, `truncated` is `3`, `clamped` is `0` and `small` is `255`.

A cast to an integer type that can't hold the value gives the nearest value it can: the largest or smallest of the type, or 0 for a negative value going into an unsigned type. Floats cast the same way, after the fraction is cut off; a float holding `inf` or another special value keeps it. Clamping counts as overflow: when the compiler can work out the value, as for `small` above, it warns, and with `--check-overflow` the warning is an error that stops the build. With `--check-overflow`, a cast that clamps while the program runs stops it too.

**`const_cast` rules**
- The target must be a pointer or reference type, and only `const` and `volatile` may differ between the two types.
- Writing through the result is only safe when the original object wasn't declared `const`, as with `n` above.
- To get a non-const copy of a value, just assign it to a non-const variable; no cast is needed.

### Casting to an rvalue reference

`static_cast<T&&>(x)` lets `x` be moved from, so a move constructor or move assignment is chosen instead of a copy. The core library wraps this as `std::move(x)`. See [Copying and moving](#copying-and-moving).

## Checking types with is, as and can

`value is T` is `true` when the value's type, while the program runs, is exactly `T`. `value as T` gives the value as a `T`: the value itself when it is one, and otherwise the value converted to `T`, as long as it converts implicitly or with `static_cast`. It stops the program with a runtime error when it can't. `value can T` is `true` when `value as T` would work, so `is` is the strict check and `can` the loose one.

| Value | `is` checks | `as` gives | `can` checks |
|---|---|---|---|
| A [variant](#variants) | Which alternative it holds now | The value it holds, converted to `T` | Whether the alternative it holds now converts to `T` |
| A `var` | Whether it holds a number of that kind (any integer for an integer type, any float for a float type), a `bool`, a `char`, a string or an object of type `T` | The value, converted to `T`: any number becomes any integer or float type and a `char` becomes an integer; an object only as its own type, which can be changed through it | Whether `as` would work; for a hardware integer that also means the value isn't `inf`, `nan`, `undefined` or `indeterminate` |
| An object of a class with virtual functions, or a pointer to one | Whether the object's real type is `T` or derives from it | A reference (or pointer) to it as a `T` | The same as `is` |
| Any other value | (an error: `is` only checks values whose type can change while the program runs) | The value converted to `T`, the same as `static_cast<T>` | Decided while compiling: `true` or `false` |

```walnut
class Shape {
public:
    function sides() const virtual -> int { return 0; } end function sides
} end class Shape

class Square inherits Shape {
public:
    int: side = 3;
    function sides() const override -> int { return 4; } end function sides
} end class Square

class Circle inherits Shape { } end class Circle

function main() -> int {
    Square: sq;
    Circle: ci;
    Shape&: s = sq;
    Shape*: p = &ci;
    bool: s_is_square = s is Square;
    bool: p_is_square = p is Square*;
    int: side = (s as Square).side;
    var d = 2.5;
    bool: d_is_float = d is float;
    bool: d_is_int = d is int;
    bool: d_can_int = d can int;
    int: whole = d as int;
    variant(int, string): v = 5;
    bool: v_can_float = v can float;
    double: wide = v as double;
    int: plain = 42;
    bool: plain_can_string = plain can string;
    return 0;
} end function main
```

Here `s_is_square` is `true`, `p_is_square` is `false`, `side` is `3`, `d_is_float` is `true`, `d_is_int` is `false`, `d_can_int` is `true`, `whole` is `2`, `v_can_float` is `true`, `wide` is `5.0` and `plain_can_string` is `false`.

**as strict.** `value as strict T` is the strict form of `as`: it needs the value to be a `T` already, just as `is` does, and gives the variant's alternative or the `var`'s value itself. On a variant, plain `as` also gives the alternative itself, which can be assigned to, when `T` is one of the variant's types and none of its other types converts to `T`: `v as int = 9` works on a `variant(int, string)`. When other types do convert, as in a `variant(int, float)`, `as int` gives a converted copy, so write `(v as strict int) = 9` to assign to the variant's own `int`.

`is` also checks for special values: `x is nan`, `x is undefined`, `x is indeterminate` and `x is inf`; see [Special values](#special-values).

Walnut rejects an `is` or `as` that can never work, such as `v is float` for a `variant(int, string)`, `v as char` (no type it holds converts to `char`), or `is` on a class that doesn't derive from the one tested. `can` never rejects one: it is `false` instead, so it also works in templates to ask whether a type converts. A pointer `as` on a null pointer gives `nullptr`.

`is`, `as` and `can` sit with the comparison operators, so `v is int && ok` means `(v is int) && ok`. `can` and `strict` aren't reserved words: they only mean this right after a value and right after `as`, so they still work as names.

## Control flow

### if

`if` needs `then` before its block, and so does every `else` branch. Blocks always need braces.

```walnut
function size_name(int: x) -> string {
    if (x > 10) then {
        return "big";
    } else if (x > 3) then {
        return "medium";
    } else then {
        return "small";
    }
} end function size_name

function main() -> int {
    string: a = size_name(20);
    string: b = size_name(5);
    string: c = size_name(1);
    return 0;
} end function main
```

Here `a`, `b` and `c` are `"big"`, `"medium"` and `"small"`. `if constexpr` chooses a branch at compile time; see [Compile-time code](#compile-time-code).

**Declaring in a condition.** A branch's condition can declare a variable. The branch runs when the value tests as true, and the variable exists only inside that branch.

```walnut
function lookup(int: key) -> int {
    return key * 2;
} end function lookup

function main() -> int {
    int: result = 0;
    if (int: found = lookup(0)) then {
        result = found;
    } else if (int: second = lookup(5)) then {
        result = second + 1;
    }
    return 0;
} end function main
```

Here `result` is `11`: `lookup(0)` is 0, which tests as false.

### Loops

```walnut
function main() -> int {
    int: sum = 0;
    for (int: i = 0; i < 3; ++i) {
        sum += i;
    }
    for (int: j = 0, j < 2, j++) sum += 10;

    int: k = 0;
    while (k < 3) {
        ++k;
    }
    do {
        --k;
    } while (k > 0);

    int: count = 0;
    for (char: c in "ab") {
        ++count;
    }
    return 0;
} end function main
```

Here `sum` is `23`, `k` ends at `0`, and `count` is `2`.

**`for`**
- The three parts can be separated by `;` or `,`, and any part can be left out: `for (;;)` loops forever.
- `for (T: x in items)` loops over arrays, strings, generators, and classes that provide `begin()` and `end()` (see [Looping over your own classes](#looping-over-your-own-classes)).
- `for (var: c in v)` loops over a `var` holding a string, giving each character as a `var`. If the `var` holds anything else, the program stops with a runtime error.
- `for (T: x in {1, 2, 3})` loops over a brace list. With `auto`, the elements must share a common type.
- `for (auto: [a, b] in pairs)` unpacks each element as it goes.
- When the loop variable is a copy or a `const` reference (`for (T: x in items)`, `for (const T&: x in items)`, `for (auto: [a, b] in pairs)`), the loop reads the container through `const`, so it uses `const` versions of `begin()` and `end()` when the class has them. That keeps the container's [known order](Documentation/Library/collections.md#known-order). A loop whose variable is a non-`const` reference uses the non-`const` versions.
- A counting loop such as `for (unsigned long int: i = 0; i < n; ++i)` whose body never changes `i` (no assignment, `++`, `&i`, non-`const` reference to it, or lambda capturing everything by reference) steps `i` without the overflow and special-value checks a general `++` makes, since `i < n` already proves the next value fits. Nothing changes in what the loop does.
- When that loop is `for (unsigned long int: i = 0; i < c.size(); ++i)` over a `Vector`, `DynamicArray` or `SmallVector` of numbers, characters, `bool`, enums, pointers or `string`, and the body makes no calls and only uses `c` as `c[...]`, then `c[i]` skips its bounds check (the condition just made it) and the size is read straight from the container. With any call in the body, `c[i]` stays checked, because the call could shrink `c`.

**Loop bodies.** `while`, `do ... while` and `for` can take a single statement instead of a block.

**Jumps**
- `break;` leaves the loop and `continue;` goes to the next iteration.
- `repeat;` runs the current iteration again from the top of the body, without checking the condition or running the `for` increment.
- A loop can be given a label, written as a name and a colon before it. `break label;`, `continue label;` and `repeat label;` then act on that loop instead of the innermost one, so an inner loop can leave or continue an outer one.

```walnut
function main() -> int {
    int: tries = 0;
    int: last = 0;
    for (int: i = 0; i < 2; ++i) {
        ++tries;
        last = i;
        if (tries < 3) then {
            repeat;
        }
    }
    return 0;
} end function main
```

Here the body runs 4 times (three times with `i` at 0, once with `i` at 1), so `tries` is `4` and `last` is `1`.

```walnut
function main() -> int {
    int: found = -1;
    rows: for (int: r = 0; r < 5; ++r) {
        for (int: c = 0; c < 5; ++c) {
            if (c > r) then {
                continue rows;
            }
            if (r * c == 6) then {
                found = r * 10 + c;
                break rows;
            }
        }
    }
    return 0;
} end function main
```

Here `found` is `32`: the search stops at `r` = 3, `c` = 2, and `continue rows` skips the rest of each row once `c` passes `r`.

- Any `for`, `for ... in`, `while` or `do ... while` loop can have a label.
- The label must belong to a loop around the jump; anything else is an error. A label is only visible inside its own loop, so two separate loops can use the same label.
- Labelled jumps work in `constexpr` functions too.

### Loops that never end

The compiler looks for loops and recursion that can't stop. When it's certain, that's an error; when the loop could still stop through something it calls, it's a warning.

| Code | Result |
|---|---|
| A condition that's always true (`while (true)`, `for (;;)`, an unsigned value `>= 0`) and nothing in the loop that leaves it: no `break`, `return`, `throw` or `goto`, and no calls | Error: the loop never ends |
| The same, but the loop calls something | Warning: it can only stop if something it calls throws or ends the program |
| A condition that only reads local variables, none of which the loop changes, and nothing that leaves the loop | Error once the loop starts, or a warning when the loop calls something |
| A `for` loop whose step moves its variable away from the bound, such as `for (int: i = 0; i < n; --i)` | Error, or a warning when the loop calls something |
| A function whose every call reaches a call to itself before it can return, such as one with no base case | Error |

```walnut
function wait(int: ready) -> void {
    while (ready == 0) {
        ready = 0;
    }
} end function wait
```

Here assigning `ready` counts as changing it, so this loop isn't reported, even though it still never ends. The checks only report what they can be sure of from the loop itself: a variable that is passed to a function, used with `&`, or captured by a lambda by reference is treated as changed, and a loop that might leave through `break`, `return`, `throw` or `goto` anywhere inside it isn't reported. A `while (true)` loop with a `break` inside is fine.

A loop that only gets stuck at run time, such as one waiting for a value a function never returns, can be stopped with [`--check-loops`](#safety-checks), and runaway recursion with `--check-recursion`.

### Comprehensions

`[expression for (T: x in items)]` builds a [`Vector`](Documentation/Library/collections.md) from a loop in one line, as in Python. An `if (condition)` clause keeps only some of the values, and more `for` clauses loop inside each other, from left to right.

```walnut
import module.collections

function main() -> int {
    std::collections::Vector<int>: numbers = {1, 2, 3, 4, 5, 6};
    auto: squares = [n * n for (int: n in numbers)];
    auto: even_squares = [n * n for (int: n in numbers) if (n % 2 == 0)];
    auto: pairs = [a * 10 + b for (int: a in {1, 2}) for (int: b in {7, 8})];
    std::collections::OrderedMap<string, int>: stock;
    stock["apples"] = 3;
    stock["pears"] = 0;
    auto: available = [name for (auto: [name, count] in stock) if (count > 0)];
    return 0;
} end function main
```

Here `squares` holds `1, 4, 9, 16, 25, 36`, `even_squares` holds `4, 16, 36`, `pairs` holds `17, 18, 27, 28` and `available` holds `"apples"`.

- The result is a `std::collections::Vector` of the expression's type, without `const`. A comprehension loads the collections library by itself, so it works without an `import`.
- The `for` clauses are written like [`for ... in`](#loops), with a type or `auto` and with `[a, b]` unpacking, and can go through anything a `for ... in` can.
- An `if` clause can use every name from the clauses before it, and later clauses can use earlier names: `[x + y for (int: x in xs) if (x > 0) for (int: y in ys)]`.
- The expression and the conditions can use the variables around the comprehension.

### goto

`goto name;` jumps to `label name;` in the same function. The label is a statement of its own, so no `:` is involved.

```walnut
function find(int: target) -> int {
    int: found = -1;
    for (int: a = 0; a < 10; ++a) {
        for (int: b = 0; b < 10; ++b) {
            if (a * b == target) then {
                found = a * 10 + b;
                goto done;
            }
        }
    }
    found = -2;
    label done;
    return found;
} end function find

function main() -> int {
    int: hit = find(12);
    int: miss = find(97);
    return 0;
} end function main
```

Here `hit` is `26` and `miss` is `-2`.

- A goto can jump backwards or forwards, out of any number of blocks, to a label in its own block or in a block around it. It can't jump into a block it isn't inside, such as the body of an `if` or a loop it isn't in.
- A forward jump can't skip a variable declaration in the label's block, because the variable would exist without being initialized. Declare the variable before the `goto`, or put it in its own `{ }` block.
- Each label name can be used once per function. Labels and loop labels are separate, and `label` and `goto` are still usable as ordinary names elsewhere.
- Labelled `break` and `continue` cover most uses of `goto` more clearly; `goto` is there for state machines, shared clean-up code at the end of a function, and code translated from C.

### Looping over your own classes

`for (T: x in obj)` works on any class with a `begin()` method and an `end()` method that take no arguments. They return an iterator, which needs three operators:

| Operator | Used for |
|---|---|
| `operator(!=)` | Checking whether the loop has reached `end()` |
| `operator(++)` (prefix, no parameter) | Moving to the next element |
| `operator(*)` (unary) | Getting the current element; return `T&` to let the loop change elements through `T&: x` |

A plain pointer is already an iterator, so a class that stores its elements in an array can return `T*` from both methods.

```walnut
class Countdown {
    int: start;
public:
    constructor(int: s) : start = s { }

    class Step {
    public:
        int: n;
        constructor(int: x) : n = x { }
        operator(!=) function(const Step&: other) const -> bool {
            return n != other.n;
        }
        operator(++) function() -> Step& {
            --n;
            return *this;
        }
        operator(*) function() const -> int {
            return n;
        }
    } end class Step

    function begin() const -> Step {
        return Step(start);
    } end function begin

    function end() const -> Step {
        return Step(0);
    } end function end
} end class Countdown

function main() -> int {
    int: total = 0;
    for (int: n in Countdown(3)) {
        total = total * 10 + n;
    }
    return 0;
} end function main
```

Here `total` is `321`.

- `end` is a keyword, but it can be used as the name of a method, as above, and called as `list.end()`, or as just `end()` inside the class (see [Keywords as function and method names](#source-files)).
- `begin()` and `end()` are called once, before the loop starts. A `const` object uses the `const` versions.
- Labelled `break` and `continue`, structured bindings (`for (auto: [k, v] in map)`) and `T&` loop variables all work as they do for arrays.
- The [collections library](Documentation/Library/collections.md) uses this for all of its containers.
- Instead of writing an iterator class like `Step`, a class can use one from the [iterators library](Documentation/Library/iterators.md), such as `std::iterators::Pointer<T>` for elements stored one after another, which also has a backwards form.

### switch

`switch` works on integers, characters, enums, `string` and `text`. A case that runs into the next case gets a warning, unless you end it with `fallthrough;` to show the fall-through is intended. `break;` ends a case.

```walnut
function describe(int: n) -> int {
    int: score = 0;
    switch (n) {
        case 1: score = 1; break;
        case 2: score = 20; fallthrough;
        case 3: score += 3; break;
        default: score = 100;
    }
    return score;
} end function describe

function main() -> int {
    int: a = describe(1);
    int: b = describe(2);
    int: c = describe(9);
    return 0;
} end function main
```

Here `a` is `1`, `b` is `23` and `c` is `100`.

A switch on a string compares the whole string with each case, the same as a chain of `==` tests. The cases can be `string` or `text` literals:

```walnut
function command(string: word) -> int {
    switch (word) {
        case "start": return 1;
        case "stop": return 2;
        case `pause`: return 3;
        default: return 0;
    }
} end function command

function main() -> int {
    int: a = command("stop");
    int: b = command("jump");
    return 0;
} end function main
```

Here `a` is `2` and `b` is `0`.

### match

`match` picks the first case whose pattern fits a value. It is like a `switch` that can also compare with `<`, test types, take structs and variadic parameters apart and name the parts, and it can be used both as a statement and as an expression that gives a value.

```walnut
function describe(int: n) -> string {
    return match (n) {
        case 0 => "zero",
        case 1, 2, 3 => "small",
        case < 0 => "negative",
        case in {10, 100, 1000} => "round",
        case _ if (n % 2 == 0) => "even",
        default => "odd"
    };
} end function describe

function main() -> int {
    string: a = describe(2);
    string: b = describe(-4);
    string: c = describe(100);
    string: d = describe(8);
    string: e = describe(7);
    return 0;
} end function main
```

Here `a` is `"small"`, `b` is `"negative"`, `c` is `"round"`, `d` is `"even"` and `e` is `"odd"`.

**Cases**
- `case pattern => ...` runs when the pattern fits. Several patterns separated by commas fit when any of them does.
- `case pattern if (condition) => ...` also needs the condition, which can use the names the pattern gives.
- `default => ...` runs when no case fits, and has to be the last case.
- Cases are tried in order and only the first one that fits runs. Nothing falls through, so no `break` is needed, and `break` or `continue` in a case acts on the loop around the `match`.
- `match` is only special when it is followed by `(...)` and `{`, so a function or variable called `match` keeps working.

**As a statement**, a case runs one statement or a block: `case 1 => count++;` or `case 1 => { ... }`. A `return` in it returns from the function.

**As an expression**, a case gives a value, and the cases are separated by commas. Every case has to give the same type. When no case fits and there is no `default`, it throws a `std::errors::match_error`.

**Patterns**

| Pattern | Fits when |
|---|---|
| `5`, `"text"`, `Color::red`, `limit + 1` | The value is `==` to it |
| `< 0`, `>= limit`, `!= 3`, `== x` | The comparison with the value is true |
| `in items`, `not in items` | The value is, or isn't, [in](#in-and-not-in) `items`, which can be a brace list |
| `_` | Always |
| `T: name` | The value is a `T`; it is then called `name` |
| `is T` | The value is a `T` |
| `(p1, p2, ...)` | The value is a struct, tuple or fixed-size array whose parts fit `p1`, `p2` and so on |
| `()`, `(p1, p2)`, `(first, rest...)` | On a variadic parameter: the arguments it got, see below |

```walnut
struct Point {
    int: x;
    int: y;
} end struct Point

class Shape {
public:
    function name() const virtual -> string { return "shape"; } end function name
} end class Shape

class Square inherits Shape {
public:
    int: side = 2;
    function name() const override -> string { return "square"; } end function name
} end class Square

function kind(variant(int, string, double): v) -> string {
    match (v) {
        case int: n if (n > 100) => return "a big int";
        case int: n => return "the int " + n.to_string();
        case string: s => return "the string " + s;
        default => return "something else";
    }
    return "";
} end function kind

function where(const Point&: p) -> string {
    return match (p) {
        case (0, 0) => "origin",
        case (0, y) => "on the y axis at " + y.to_string(),
        case (x, _) if (x < 0) => "left",
        default => "right"
    };
} end function where

function area(const Shape&: s) -> int {
    return match (s) {
        case Square: sq => sq.side * sq.side,
        default => 0
    };
} end function area

function main() -> int {
    string: a = kind(7);
    string: b = kind(500);
    string: c = kind("hi");
    string: d = where(Point{0, 4});
    string: e = where(Point{-2, 9});
    Square: sq;
    int: f = area(sq);
    return 0;
} end function main
```

Here `a` is `"the int 7"`, `b` is `"a big int"`, `c` is `"the string hi"`, `d` is `"on the y axis at 4"`, `e` is `"left"` and `f` is `4`.

**Type patterns.** On a [variant](#variants), a `var`, or a class with virtual functions (an object, a reference or a pointer), `T: name` checks the type while the program runs, the same as [`is` and `as strict`](#checking-types-with-is-as-and-can). On any other value it is decided from the value's type when the program is compiled. For a class type the name refers to the object itself, so nothing is copied; for a pointer or a built-in type such as `int` or `string` the name holds a copy. Write the pointer type to match a pointer: `case Square*: sq => sq->side`.

**Taking a value apart.** Inside `( )` each part has its own pattern: a name gives that part the name, `_` skips it, `T: name` checks its type, and anything else (a literal, `< 0`, `in ...`) tests it. On a struct, a `std::collections::Tuple` or a fixed-size array this works like a [structured binding](#variables), so it needs one pattern for each part. A `( )` around a single value without a comma is just a value in parentheses.

**Variadic parameters.** When the value is a variadic parameter, either a runtime one (`int...: xs`) or a template pack (`Ts...: args`), the patterns in `( )` describe its arguments:

- `()` fits when there are none, `(a)` when there is exactly one, `(a, b)` when there are two, and so on.
- `(first, rest...)` fits when there is at least one, and `rest` holds the others. `(a, b, ...)` fits two or more without naming the rest.
- The arguments can be tested like any other parts: `(0, rest...)`, `(int: n, rest...)`, `(_, _, last)`.
- For a template pack, `rest` is a pack too: `rest...` expands it, `countof(rest)` counts it and `rest[0]` reads from it. A case whose count or types can't fit the call is left out when the function is compiled for those arguments, the same as an `if constexpr`, so its code only has to make sense for the arguments it fits. Type patterns on a pack check the arguments' types when the program is compiled.
- For a runtime variadic parameter, `rest` is an `array[]` of the remaining values, and `rest...` passes them on to another variadic parameter (see [Variadic parameters](#variadic-parameters)).
- A variadic parameter only takes list patterns and `_`.

```walnut
template <typename... Ts>
function total(Ts...: args) -> int {
    return match (args) {
        case () => 0,
        case (first, rest...) => first + total(rest...)
    };
} end function total

template <typename... Ts>
function describe(Ts...: args) -> string {
    return match (args) {
        case () => "nothing",
        case (int: n) => "one int, " + n.to_string(),
        case (string: s, rest...) => "starts with " + s + ", then " + countof(rest).to_string() + " more",
        default => "something else"
    };
} end function describe

function largest(int...: xs) -> int {
    match (xs) {
        case () => return 0;
        case (only) => return only;
        case (first, rest...) => {
            int: best = largest(rest...);
            return first > best ? first : best;
        }
    }
    return 0;
} end function largest

function main() -> int {
    int: t = total(1, 2, 3);
    string: a = describe();
    string: b = describe(7);
    string: c = describe("x", 1, 2.5);
    string: d = describe(1.5);
    int: m = largest(4, 9, 2);
    return 0;
} end function main
```

Here `t` is `6`, `a` is `"nothing"`, `b` is `"one int, 7"`, `c` is `"starts with x, then 2 more"`, `d` is `"something else"` and `m` is `9`.

## Functions

```walnut
function add(int: a, int: b = 10) -> int {
    return a + b;
} end function add

function add(string: a, string: b) -> string {
    return a + b;
} end function add

function increment(int&: value) -> void {
    ++value;
} end function increment

function twice(int: x) -> {
    return x * 2;
} end function twice

function sum(int...: values) -> int {
    int: total = 0;
    for (int: v in values) {
        total += v;
    }
    return total;
} end function sum

function apply(function(int) -> int: fn, int: v) -> int {
    return fn(v);
} end function apply

function main() -> int {
    int: n = 1;
    increment(n);
    int: a = add(1);
    string: s = add("a", "b");
    int: t = sum(1, 2, 3);
    int: applied = apply(twice, 5);
    return 0;
} end function main
```

Here `n` is `2`, `a` is `11`, `s` is `"ab"`, `t` is `6` and `applied` is `10`.

**Parameters** are written like variables: `type: name`.
- `T&` passes by reference, and `const T&` by read-only reference.
- A parameter can have a default value (`int: b = 10`). It doesn't have to be the last parameter: when a call has no argument that fits it, it takes its default and the arguments go on to the next parameters. `function label(int: n = 1, string: s)` can be called as `label("x")` or `label(2, "x")`.
- A parameter with a default can't be followed by a parameter of the same type that has no default, unless a parameter that always needs an argument comes between them, because a call couldn't tell which one an argument is for. Two defaulted parameters of the same type are fine: plain arguments fill them from the left, and a [keyword argument](#keyword-arguments) can give any of them. The rule also applies to [variadic parameters](#variadic-parameters) with a default, and to a variadic parameter coming after a defaulted one: `function f(int: a = 1, int...: rest)` is an error, while `function g(int: a = 1, string: s, int: b)` and `function h(int: a = 1, int: b = 2)` are fine.
- Any parameter can be given by name in a call, as in `h(b = 5)`. See [Keyword arguments](#keyword-arguments).
- `T...: name`, `T...[3]: name` and `T...<3>: name` take several arguments at once. See [Variadic parameters](#variadic-parameters).
- `function(int) -> int` is the type of a function (or lambda) that takes an `int` and returns an `int`. See [Function types](#function-types).

**Return types**
- `-> T` gives the return type.
- `->` with no type works the type out from the `return` statements.
- No arrow at all returns a dynamic `var`.
- A `void` function needs no `return`.

**Overloading.** Functions can be overloaded on their parameter types. When a template and an ordinary function match a call equally well, the ordinary one is used.

**Order matters.** A function can only be called below the line that declares it, the same as a variable. A function can call itself, and the methods of a class can call each other in any order. To use a function earlier, declare it first with a prototype (`function f(int: x) -> int;`) and define it later, or mark it `hoist`. See [Declaration order](#declaration-order). `extern` functions and [methods defined outside their class](#defining-methods-outside-the-class) always need a prototype.

**Nesting.** Functions can be declared inside other functions.

### Variadic parameters

A variadic parameter takes several arguments of one type and holds them as an array. `countof(x)` gives how many it got. Functions, methods, constructors, operators and lambdas can all have them. There are three kinds:

| Parameter | Takes | Default value |
|---|---|---|
| `T...: x` | Any number, including none | Not allowed |
| `T...[N]: x` | Up to `N` | Allowed: missing arguments are filled with it, so `x` always holds `N` |
| `T...<N>: x` | Exactly `N` | Allowed: missing arguments are filled with it, so the call may pass fewer than `N` |

```walnut
function sum(int...: xs) -> int {
    int: total = 0;
    for (int: v in xs) {
        total += v;
    }
    return total;
} end function sum

function three(int...[3]: xs = 1) -> int {
    return xs[0] + xs[1] + xs[2];
} end function three

function pair(int...<2>: xs = 7, string: s) -> int {
    return xs[0] + xs[1] + static_cast<int>(countof(s));
} end function pair

function main() -> int {
    int: a = sum(1, 2, 3);
    int: b = three(5);
    int: c = pair(1, "ab");
    int: d = pair("ab");
    return 0;
} end function main
```

Here `a` is `6`, `b` is `7` (`5 + 1 + 1`), `c` is `10` (`1 + 7 + 2`) and `d` is `16` (`7 + 7 + 2`).

**Mixing variadic parameters with others.** Arguments are handed out from left to right. A variadic parameter keeps taking arguments while they fit its type, and the next parameter starts at the first argument that doesn't:

```walnut
function a(int...: xs, double: y) -> int {
    return static_cast<int>(countof(xs)) * 10 + static_cast<int>(y);
} end function a

function b(int...[3]: xs, double...: ys) -> int {
    return static_cast<int>(countof(xs) * 10 + countof(ys));
} end function b

function main() -> int {
    int: a1 = a(1, 2, 3, 4.5);
    int: a2 = a(1, 2, 3);
    int: b1 = b(1, 2, 3.5, 4);
    int: b2 = b(1, 2, 3, 4, 5.5);
    int: b3 = b(2.5);
    return 0;
} end function main
```

- `a1` is `34`: `xs` gets `1, 2, 3` and `y` gets `4.5`.
- `a2` is `23`: there is no `double`, so the last argument, `3`, is converted for `y`, and `xs` gets `1, 2`.
- `b1` is `22`: `xs` stops at `3.5`, so `ys` gets `3.5, 4`. Once a call has moved on to `ys`, it doesn't go back to `xs`, so `4` is converted to `double` too.
- `b2` is `32`: `xs` is full after three, so `4` and `5.5` go to `ys`.
- `b3` is `1`: `xs` gets nothing.

The rules behind this:
- An argument goes to the earliest parameter that can still take it, as long as every later parameter that needs an argument can still get one. When two ways of splitting the arguments are equally good, the one where earlier parameters take more wins.
- Exact type matches are preferred over conversions, earlier arguments first, and this matters more than the left-to-right rule. With `function h(double...[2]: xs, int...: ys)`, `h(1, 2)` gives both values to `ys`, because they are `int`s; `h(1.5, 2)` gives `1.5` to `xs` and `2` to `ys`.
- A parameter that gets no exact match can take a converted argument, using the normal [implicit conversions](#implicit-conversions). In `a2` the `int` `3` becomes a `double`. A `double` can't become an `int` this way, so `function p(double...: xs, int: y)` can't be called as `p(1.5, 2.5)`.
- Once the arguments have moved on to a later parameter, they never go back to an earlier one. With `function k(int...: xs, double: y)`, the call `k(1, 2.5, 3)` is an error: `3` comes after `y` and there is nowhere left to put it.
- An unbounded `T...` placed directly before another variadic parameter of the same type `T` is an error, because the first one would always take everything. A bounded one is fine: in `function c(int...[2]: xs, int...: ys)`, `c(1, 2, 3, 4, 5)` gives `xs` two values and `ys` three. An ordinary parameter after an unbounded one is also fine, because it always gets its argument first: in `function d(double...: xs, double: y)`, `d(1.5, 2.5, 3.5)` gives `y` the `3.5`.
**Passing them on.** `name...` spreads a variadic parameter, or any array, into a call's arguments for another variadic parameter. It can be mixed with ordinary arguments, as in `sum(0, xs..., 100)`:

```walnut
function sum(int...: xs) -> int {
    int: total = 0;
    for (int: v in xs) {
        total += v;
    }
    return total;
} end function sum

function sum_plus(int: extra, int...: xs) -> int {
    return sum(xs...) + sum(extra, xs..., extra);
} end function sum_plus

function main() -> int {
    array[] int: more = {4, 5};
    int: a = sum_plus(10, 1, 2);
    int: b = sum(more..., 6);
    return 0;
} end function main
```

Here `a` is `26` (`3 + 23`) and `b` is `15`. A spread array can only go to an unbounded `T...` parameter, because its length is only known when the program runs.

### Keyword arguments

An argument can be given by the name of its parameter: `name = value`. Named arguments come after the plain ones, can be in any order, and let a call skip parameters that have defaults.

```walnut
function box(int: width = 1, int: height = 1, int: depth = 1, string: label = "box") -> string {
    return label + " " + (width * height * depth).to_string();
} end function box

class Window {
public:
    int: width;
    int: height;
    constructor(int: w = 640, int: h = 480) : width = w, height = h { }
} end class Window

function main() -> int {
    string: a = box(2, depth = 5);
    string: b = box(label = "crate", height = 3);
    string: c = box(4, 5, 6);
    Window: tall(h = 900);
    Window: wide = Window(w = 1920);
    return 0;
} end function main
```

Here `a` is `"box 10"`, `b` is `"crate 3"`, `c` is `"box 120"`, `tall` is 640 by 900 and `wide` is 1920 by 480.

- They work for functions, methods, template functions and constructors, both as `T(name = value)` and as `T: x(name = value)`.
- A parameter that is skipped gets its default. Skipping one that has no default is an error that names it.
- A name that isn't a parameter, a parameter named twice, or one a plain argument already filled is an error, and the message lists the parameters.
- A variadic parameter can't be named; its values are passed as plain arguments.
- In a template function, a parameter whose type depends on the template can be named but not skipped.
- With overloads, the first overload that has every name in the call is the one used.
- If no overload has a parameter with that name, `name = value` is an ordinary assignment passed as an argument, as it always was, so older code keeps its meaning.

### Function types

`function(parameters) -> return_type` is the type of a function or lambda value. The parameters can be variadic and have default values, written the same way as in a declaration but without names:

```walnut
function apply(function(int...[2] = 3, int) -> int: f, int: k) -> int {
    return f(k) + f(1, k) * 100;
} end function apply

function main() -> int {
    auto: add = [](int...[2]: xs = 3, int: k) -> int {
        return xs[0] + xs[1] + k;
    };
    function(int = 5) -> int: bump = [](int: n) -> int { return n + 1; };
    int: a = apply(add, 5);
    int: b = bump();
    return 0;
} end function main
```

Here `a` is `911` (`f(5)` is `3 + 3 + 5` and `f(1, 5)` is `1 + 3 + 5`) and `b` is `6`.

- A call through a function value follows the parameters of its type, with the same rules as a call to a function.
- Default values in a function type have to be constants.
- A value can be stored in a function type that differs from its own only in default values and variadic markers. The type it is called through decides: `bump` above has no default of its own, but its type gives it one, and storing a lambda with defaults in a `function(int, string) -> int` means every argument has to be passed.
- A function also fits a function type whose parameters it can be called with: a parameter taken by value or by `const` reference accepts the same type passed either way, so `[](int: x) -> bool { ... }` can be stored in a `function(const int&) -> bool` and the other way round. The result has to convert without loss (`int` to `long int` does, `long int` to `int` doesn't), and a `void` result accepts any. A non-`const` reference parameter still needs a non-`const` reference.
- A template function can be passed as a value once its template arguments are written: `std::less_than<int>`.
- When a function-type parameter is only called (or passed on to another function), the generated C++ takes the lambda as it is instead of wrapping it, so the call can be inlined as it would be for a template parameter.
- The library names the common shapes: `std::Predicate<T>`, `std::Compare<T>`, `std::Action<T>`, `std::Transform<T, U>`, `std::Combine<U, T>` and `std::Supplier<T>`, with ready-made comparators such as `std::less_than<T>`; see [core](Documentation/Library/core.md#function-types-and-comparators).

### iterable parameters

`iterable<T>` as a parameter type takes anything a `for` loop can walk through whose elements are `T`: an array, a `string` (for `iterable<char>`), a generator, or any class with `begin()` and `end()`. Each call is compiled for the argument's real type, as a template would be, but the function is written without one:

```walnut
function total(iterable<int>: values) -> int {
    int: sum = 0;
    for (int: v in values) {
        sum += v;
    }
    return sum;
} end function total

template <typename T>
function largest(iterable<T>: values) -> T {
    T: best = T();
    for (const T&: v in values) {
        if (best < v) then {
            best = v;
        }
    }
    return best;
} end function largest

function main() -> int {
    array[] int: a = {4, 9, 2};
    int: s = total(a);
    int: m = largest(a);
    char: c = largest("walnut");
    return 0;
} end function main
```

Here `s` is `15`, `m` is `9` and `c` is `'w'`.

- `iterable<T>: values` is read-only and copies nothing, like a `const` reference. `iterable<T>&: values` can change the elements, and only takes something that can be changed.
- `T` can be a fixed type, as in `total`, or a template parameter of the function, which is then worked out from the elements, as in `largest`. With a fixed type, elements that convert to it without loss also work.
- An argument that can't be walked through, or whose elements don't fit `T`, makes the function not a candidate for that call, so another overload can be chosen.
- `iterable` works for parameters of functions and methods. It isn't a type of its own, so it can't be used for variables or results.
- The [iterators library](Documentation/Library/iterators.md) has functions written this way, such as `std::iterators::count_if` and `std::iterators::max_of`.

### main

`main` can return `int` (the program's exit code) or `void`.

To receive command-line arguments, declare `function main(array[] string: args) -> int`. `args` holds only the arguments, not the program's name.

### Function qualifiers

These go after the parameter list:

| Qualifier | Meaning |
|---|---|
| `nodiscard` or `nodiscard("why")` | Ignoring the result is a warning; silence it with `discard_nodiscard(f())` |
| `noexcept`, `noexcept(condition)` | The function doesn't throw |
| `consteval` | Must be evaluated at compile time |
| `async` | A coroutine that returns `task<T>` (see [Coroutines](#coroutines)) |
| `memo` (or `memoize`), `memo(N)`, `memo threadsafe` | Remembers results by argument, so a repeat call returns the kept result (see [Memoized functions](#memoized-functions)) |
| `const`, `virtual`, `override` | For methods (see [Classes and structs](#classes-and-structs)) |

These go before `function`: `constexpr`, `inline`, `static`, `hoist`, and the visibility words.

```walnut
function checked(int: x) nodiscard("the result is the answer") -> int {
    return x * 3;
} end function checked

function quiet() noexcept -> int {
    return 1;
} end function quiet

function main() -> int {
    discard_nodiscard(checked(2));
    int: result = checked(2);
    bool: safe = noexcept(quiet());
    return 0;
} end function main
```

Here `result` is `6` and `safe` is `true`.

**Overloading on `const`.** A method can have a `const` and a non-`const` version with the same parameters, such as `function at(long int: i) const -> const T&` and `function at(long int: i) -> T&`. A `const` object calls the `const` one; any other object calls the non-`const` one.

### Checking arguments with expects

`expects(condition, error)` at the start of a body says what the arguments have to be. When the condition is false, the function throws `error`:

```walnut
class crypto_error {
public:
    string: message;
    constexpr constructor(string: m) : message = m { }
} end class crypto_error

enum Algorithm { sha256, sha512, md5 }

function make_password(unsigned long int: length) -> string {
    expects(length >= 8, "a password needs at least 8 characters");
    return "password";
} end function make_password

function hkdf(Algorithm: algorithm, unsigned int: rounds) -> int {
    expects(algorithm == Algorithm::sha256 || algorithm == Algorithm::sha512, crypto_error("hkdf works with sha256 or sha512"));
    expects(rounds > 0);
    return 1;
} end function hkdf

function main() -> int {
    int: a = hkdf(Algorithm::sha256, 3);
    return 0;
} end function main
```

**Checked while compiling.** When a call passes values the compiler knows (literals, `constexpr` values, enum constants), the condition is worked out at that call. A call that breaks it is a compile error at the call, not an exception later:

```
this call to 'make_password' breaks its 'expects(length >= 8)', so it would throw 'precondition_error': "a password needs at least 8 characters"
```

A call whose values are only known at run time, such as `make_password(n)` with `n` read from input, is checked when it runs, and throws.

- The second argument is what gets thrown: any value, such as `crypto_error("...")`. A string on its own throws a [`std::errors::precondition_error`](Documentation/Library/core.md#errors) with that message, and leaving it out gives one whose message shows the condition, such as `expects failed: rounds > 0`.
- `expects` goes at the start of a function, method, constructor or operator body, before any other statement, and there can be several. Anywhere else it's an error, because a check further down isn't about the arguments any more.
- The condition can use the parameters, constants and `constexpr` functions. Parts that need the object (`self.size`) or a variable are only checked at run time.
- Because a failed check throws, a `noexcept` function can't use `expects`.
- Inside a `constexpr` function, a failed `expects` while compiling is a compile error with its message; see [Exceptions while compiling](#exceptions-while-compiling).
- Calls into a [library](#libraries-and-object-files) are checked too. A header that holds the code has its `expects` in it already. For a function the header only declares with `extern` (or a method defined outside its class), `walnut build -c`, `--static` and `--shared` copy its `expects` into the library's `.walnut` file, and a program that uses the library checks its calls against them. An `expects` that uses names from inside a class other than its parameters stays a run-time check there.

### Memoized functions

`memo` (or `memoize`) after the parameter list makes a function remember its results. The first call with some arguments runs the body and keeps the result; a later call with arguments that are `==` to those gets the kept result without running the body. Recursive calls go through the same memory, so a memo `fib` is fast with no extra code:

```walnut
import module.io

unsigned long int: runs = 0;

function fib(unsigned long int: n) memo -> unsigned long int {
    ++runs;
    if (n < 2) then { return n; }
    return fib(n - 1) + fib(n - 2);
} end function fib

function main() -> int {
    std::io::println(fib(90ul), " ", runs);
    std::io::println(fib(90ul), " ", runs);
    invalidate fib(90ul);
    std::io::println(fib(90ul), " ", runs);
    invalidate fib;
    std::io::println(fib(10ul), " ", runs);
    return 0;
} end function main
```

This prints `2880067194370816120 91`, the same again, then `2880067194370816120 92` and `55 103`: the first call runs the body once for each of `0` to `90`, the second runs nothing, `invalidate fib(90ul);` forgets only that one result, and `invalidate fib;` forgets every result.

- `memo(N)` keeps at most `N` results, forgetting the oldest one first when it's full. Plain `memo` keeps every result until it's invalidated.
- `memo threadsafe` lets several threads call the function at once. Plain `memo` is for one thread at a time. Two threads that miss at the same moment may both run the body; one result is kept.
- `invalidate f;` forgets every result of every `memo` overload named `f`. `invalidate f(args);` forgets one result; it needs every argument written out, in order, with no names or defaults left to fill in.
- Each parameter's type needs `==`, since that's how a call finds its result: built-in types, strings, pointers (compared by address), enums, and classes with an `operator(==)` or the automatic one all work. A class with a `hash()` method is found faster.
- Parameters can be values or `const` references. A non-`const` reference, an `&&` reference or a variadic parameter is an error, because the function could change it or `memo` couldn't keep a copy of it.
- The function has to return a value (not `void`, a reference or a coroutine). It can't also be `async`, `consteval`, `virtual`, `override` or `extern`. Lambdas, constructors, destructors and operators can't be `memo`; give the work to a `memo` function and call it.
- A function template remembers results separately for each set of template arguments, and `invalidate` on its name forgets all of them.
- The body should give the same result for the same arguments. `memo` doesn't check that: a body that reads a global, the clock or random numbers will keep whatever it got the first time, until it's invalidated.

**Methods.** A `memo` method is keyed on its object's value as well as its arguments, so two objects that are `==` share results, and changing a field just leads to a different key instead of a stale result. The method has to be `const` (or take `const &self`), and the class needs `==`:

```walnut
import module.io

int: runs = 0;

class Rect {
public:
    float: w = 0.0;
    float: h = 0.0;
    constructor(float: a, float: b) : w = a, h = b { }

    function area() const memo -> float {
        ++runs;
        return w * h;
    } end function area
} end class Rect

function main() -> int {
    Rect: a(2.0, 3.0);
    Rect: b(2.0, 3.0);
    std::io::println(a.area(), " ", b.area(), " ", runs);
    a.w = 4.0;
    std::io::println(a.area(), " ", runs);
    invalidate a.area();
    invalidate Rect::area;
    return 0;
} end function main
```

This prints `6 6 1` and then `12 2`. `invalidate a.area();` forgets the result for an object equal to `a`, and `invalidate Rect::area;` forgets them all.

For values that belong to one object rather than to a set of arguments, a [lazy field](#lazy-fields) is lighter, and [`std::cache`](Documentation/Library/cache.md) is there when you need eviction policies, statistics or versioned values.

## Exceptions

Any value can be thrown: a number, a string or an object.
- `catch (T: name)` catches values of type `T`. `catch (const T&: e)` avoids a copy.
- `catch (...)` catches anything, and must come last.
- `throw;` on its own rethrows the exception currently being handled.
- The library's exceptions are in the namespace `std::errors`: [`collection_error`](Documentation/Library/collections.md#errors) from `collections`, [`format_error`](Documentation/Library/io.md) and [`input_error`](Documentation/Library/io.md#reading-input) from `io`, [`pointer_error`](Documentation/Library/memory.md#errors) and [`arena_error`](Documentation/Library/memory.md#errors) from `memory`, [`optional_error`](Documentation/Library/optional.md#errors) from `optional`, [`linalg_error`](Documentation/Library/linalg.md) from `linalg`, [`statistics_error`](Documentation/Library/statistics.md) from `statistics`, [`graph_error`](Documentation/Library/graphs.md) from `graphs`, [`time_error`](Documentation/Library/time.md) from `time`, [`network_error`](Documentation/Library/networking.md) from `networking`, [`crypto_error`](Documentation/Library/crypto.md) from `crypto`, [`precondition_error`](Documentation/Library/core.md#errors) from a failed [`expects`](#checking-arguments-with-expects), [`audio_error`](Documentation/Library/audio.md#errors) from `audio` and [`video_error`](Documentation/Library/video.md#errors) from `video`. Each has `what()`, which gives the message.
- `noexcept(expression)` is `true` when the expression can't throw.

```walnut
class Problem {
public:
    int: code;
    constructor(int: c) : code = c { }
} end class Problem

function risky(int: kind) -> int {
    if (kind == 1) then {
        throw 42;
    }
    if (kind == 2) then {
        throw "boom";
    }
    if (kind == 3) then {
        throw Problem(7);
    }
    return 0;
} end function risky

function main() -> int {
    int: total = 0;
    for (int: k = 1; k <= 3; ++k) {
        try {
            risky(k);
        } catch (int: e) {
            total += e;
        } catch (string: s) {
            total += static_cast<int>(countof(s));
        } catch (const Problem&: p) {
            total += p.code;
        } catch (...) {
            total = -1;
        }
    }
    try {
        try {
            throw 5;
        } catch (int: e) {
            throw;
        }
    } catch (int: e) {
        total += e;
    }
    return 0;
} end function main
```

Here `total` ends as `58`: 42, plus 4 for `"boom"`, plus 7, plus the rethrown 5.

### finally

A `finally` block goes after the last handler, or straight after the `try` block when there are no handlers. It always runs when the try statement is left, however that happens: the try block finishing, a handler finishing, `return`, `break`, `continue`, or an exception that no handler caught (which carries on outward once `finally` is done). That makes it the place for cleanup that has to happen either way, such as closing a file or releasing a lock.

```walnut
import module.io

function load(int: id) -> int {
    std::io::println("opening");
    try {
        if (id < 0) then {
            throw "bad id";
        }
        return id * 2;
    } catch (string: problem) {
        std::io::println(problem);
        return 0;
    } finally {
        std::io::println("closing");
    }
} end function load

function main() -> int {
    int: total = load(5) + load(-1);
    try {
        ++total;
    } finally {
        std::io::println("done");
    }
    return 0;
} end function main
```

Each call to `load` prints `opening` and then `closing`, after `return id * 2;` has worked out its value and after the handler has run, and `total` ends as `11`.

- `return` can't be used inside `finally`, since it would replace the value or exception the try statement is already leaving with. Return after the try statement instead.
- `break`, `continue` and `repeat` can't leave a `finally` block either; they can only be used for loops inside it.
- `await`, `co_yield` and `co_return` can't be used inside `finally`.
- If `finally` throws while an exception is already on its way out, the new exception is dropped and the original one carries on. If it throws after a normal exit, that exception is thrown from the try statement.

A `noexcept` function can't let an exception out, and the compiler checks the whole body: a `throw`, a call to a function that may throw, or an overloaded operator or `[]` that may throw is a compile-time error unless a `try` around it catches it. A call to a native function that isn't declared `noexcept` counts as one that may throw. Destructors are `noexcept`, so the same applies to them.

`noexcept` also reaches the generated C++, so the library's containers can move a type's values instead of copying them when its move constructor and move assignment are `noexcept`. Mark them `noexcept` whenever they only take over the other object's contents, as the library's own types do. A runtime error inside a `noexcept` function still stops the program with the usual message.

## Templates and concepts

### Function templates

```walnut
template <typename T>
function biggest(T: a, T: b) -> T {
    if (a > b) then {
        return a;
    }
    return b;
} end function biggest

template <int N>
function times(int: x) -> int {
    return x * N;
} end function times

template <typename A, typename B>
function add(A: a, B: b) -> std::traits::common_type<A, B> {
    return a + b;
} end function add

function main() -> int {
    int: big = biggest(3, 9);
    string: later = biggest<string>("a", "b");
    int: fifteen = times<3>(5);
    float: mixed = add(1, 2.5);
    return 0;
} end function main
```

Here `big` is `9`, `later` is `"b"`, `fifteen` is `15` and `mixed` is `3.5`.

**Template parameters**
- A parameter can be a type (`typename T`) or a constant (`int N`). A constant can have any integer, float, `bool`, `char`, `string` or `text` type: `template <string Name>` takes `Greeter<"hi">`.
- A parameter can have a default (`typename T = int`).
- At a call, the template arguments are deduced from the function's arguments, or given explicitly as in `biggest<string>(...)`.
- `T::name` reaches a static member, method or member type of the type that `T` stands for, such as `T::value`, `T::make()` or `T::item_type` (usable as a type, as in `Box<T::item_type>`). It works the same through a type alias: with `using Small = Box<1>;`, `Small::name()` calls `Box<1>`'s static `name`.
- A template argument left out because the parameter has a default is filled in, so `Box<1>` and `Box<1, Default>` are the same type and deduce the same way.

### Variadic templates

`typename... Ts` takes any number of types.
- `Ts...: args` declares the matching parameters.
- `args...` expands them, for example into another call.
- `countof(args)` is how many arguments were passed.
- `args[0]`, `args[1]` and so on are the arguments one at a time. The index has to be a constant, because each argument can have a different type.
- Fold expressions combine all of them with one operator: `(args + ...)`, `(args + ... + 0)`, `(args && ...)`.
- [`match`](#match) can take a pack apart into its first argument and the rest, which is the usual way to handle one argument at a time.

```walnut
template <typename... Ts>
function count(Ts...: args) -> int {
    return countof(args);
} end function count

template <typename... Ts>
function total(Ts...: args) -> int {
    return (args + ... + 0);
} end function total

template <typename... Ts>
function forward_total(Ts...: args) -> int {
    return total(args...);
} end function forward_total

function main() -> int {
    int: n = count(1, "a", 2.0);
    int: t = total(1, 2, 3);
    int: f = forward_total(4, 5);
    return 0;
} end function main
```

Here `n` is `3`, `t` is `6` and `f` is `9`.

**Pack fields.** A class template can hold a pack as a field: `Ts...: items;` declares one field for each type in `Ts`. `items[0]`, `items[1]` and so on are the fields, and the index has to be a constant, because each field can have a different type. `countof(items)` is how many there are. A brace list fills them in order, and `{values...}` expands a function's parameter pack into it. A pack field can't have an initializer. [`std::collections::Tuple`](Documentation/Library/collections.md#tuple) is a struct with one pack field.

```walnut
template <typename... Ts>
struct Row {
    Ts...: cells;
} end struct Row

template <typename... Ts>
function make_row(Ts...: values) -> Row<Ts...> {
    return Row<Ts...>{values...};
} end function make_row

function main() -> int {
    Row<int, string>: r{1, "one"};
    auto: s = make_row(2, "two", 2.5);
    r.cells[0] += 10;
    long int: width = countof(s.cells);
    auto: [number, word] = r;
    return 0;
} end function main
```

Here `r.cells[0]` is `11`, `width` is `3`, `number` is `11` and `word` is `"one"`. A function can take any `Row` with `template <typename... Ts> function f(const Row<Ts...>&: row)`, and `Row<>` holds nothing.

**Overloads with packs.** When two overloads match a call equally well, the one with more ordinary (non-pack) parameters wins, because it is the more specific one. If they have the same number, the one with no variadic parameter wins, so `constructor()` is chosen over `constructor(T...: items)` for `Box: b;`:

```walnut
template <typename... Ts>
function describe(Ts...: rest) -> string {
    return "anything";
} end function describe

template <typename... Ts>
function describe(int: first, Ts...: rest) -> string {
    return "starts with an int";
} end function describe

function main() -> int {
    string: a = describe(1, "x");
    string: b = describe("x", 1);
    return 0;
} end function main
```

Here `a` is `"starts with an int"` and `b` is `"anything"`.

### Class templates

```walnut
template <typename T>
class Box {
public:
    T: item;
    constructor(T: i) : item = i { }
    function get() const -> T {
        return item;
    } end function get
} end class Box

template <typename T, int N>
class Buffer {
public:
    array[N] T: data;
    function size() const -> int {
        return N;
    } end function size
} end class Buffer

function main() -> int {
    Box<string>: b = Box<string>("hi");
    Buffer<int, 4>: buf;
    string: got = b.get();
    int: size = buf.size();
    return 0;
} end function main
```

Here `got` is `"hi"` and `size` is `4`.

**Template arguments are required.** Naming a class template without `<...>`, as in `Box: b;`, is an error that says which arguments are missing. The exception is a template whose parameters all have defaults (or are packs): its bare name means those defaults, so with `template <typename T = int> class Counter`, `Counter: c;` is `Counter<int>: c;` and no empty `<>` is needed (writing `Counter<>` still works). A [specialization](#specialization) is the one place that still has to write its arguments, as in `template <> class Counter<> { ... }`. Inside a class template's own body, its bare name means the class being defined.

**Methods are checked when they're used.** A method of a class template is only type-checked, and only turned into C++, for a `T` it is actually called with. So a `Box<T>` can have a `sort()` that needs `<`, and `Box<Point>` still works as long as nobody calls `sort()` on it. A call that does need `<` is an error at that call, as usual. Virtual methods, constructors, destructors, `operator(=)` and conversion operators are always checked, because they can be used without being called by name.

### Variable templates

A variable template is a constant with template parameters. `name<args>` gives its value for those arguments.

```walnut
template <typename T>
constexpr long int: bits = sizeof(T) * 8;

template <typename T>
constexpr bool: is_small = bits<T> <= 32;

template <int N>
constexpr long int: factorial = N * factorial<N - 1>;

template <>
constexpr long int: factorial<0> = 1;

template <typename T>
const string: label = "a " + typeid(T);

template <typename T>
requires is_small<T>
function widen(T: x) -> long int {
    return x;
} end function widen

function main() -> int {
    static_assert(bits<int> == 32, "int is 32 bits");
    long int: f = factorial<10>;
    string: s = label<bool>;
    long int: w = widen(7);
    return 0;
} end function main
```

Here `f` is `3628800`, `s` is `"a bool"` and `w` is `7`.

- A variable template is `constexpr` or `const`, and has an initializer. A `constexpr` one is worked out while compiling, so it can go in `static_assert`, `if constexpr`, `requires` clauses, array sizes and template arguments.
- It can be [specialized](#specialization) like a function: `template <> constexpr long int: factorial<0> = 1;`. A recursive one needs a specialization (or another way to stop), because both sides of `?:` are instantiated; one that never stops is reported as going past the recursion depth limit.
- Inside a class it is `static`: `template <typename T> static constexpr long int: bits = sizeof(T) * 8;`, used as `Limits::bits<int>`.
- The [type traits](#traits) are variable templates in `std::traits`.

### Alias templates

An alias template is a name for a family of types: `template <...> using Name = type;`. `Name<args>` is that type with the arguments filled in.

```walnut
import module.collections

template <typename T>
using Grid = std::collections::Vector<std::collections::Vector<T>>;

template <typename V>
using ByName = std::collections::Map<string, V>;

template <typename T>
using Plain = std::traits::discard_cv<std::traits::discard_ref<T>>;

template <typename... Ts>
using Row = std::collections::Tuple<Ts...>;

function main() -> int {
    Grid<int>: board;
    board.push_back(std::collections::Vector<int>{1, 2, 3});
    ByName<long int>: ages;
    ages.insert("Ada", 36);
    static_assert(std::traits::is_same<Plain<const int&>, int>, "Plain drops const and &");
    Row<int, string>: r{1, "one"};
    return 0;
} end function main
```

- An alias template is the same type as what it stands for, so `Grid<int>` and `Vector<Vector<int>>` can be used interchangeably.
- Its parameters can be types, values (`template <int N> using Buf = Buffer<char, N>;`) and packs, and can have defaults.
- It can't be specialized; specialize the class it names instead.
- The [type operations](#type-operations) are alias templates in `std::traits`.
- An alias template can have a `requires` clause, like any template: `template <typename T> requires std::traits::is_integer<T> using Bits = unsigned int;`. `Bits<float>` is then a constraint error where you wrote it, and `requires { typename Bits<float>; }` is `false`. The type operations that can fail, such as `make_unsigned` (a hardware `double` has no unsigned version), `promote` (the widest type can't be promoted) and `element_type`, are constrained this way.

### Specialization

`template <>` gives a version of a template for specific arguments:

```walnut
template <typename T>
function describe(T: x) -> string {
    return "something";
} end function describe

template <>
function describe<int>(int: x) -> string {
    return "an int";
} end function describe

function main() -> int {
    string: a = describe(2.5);
    string: b = describe(3);
    return 0;
} end function main
```

Here `a` is `"something"` and `b` is `"an int"`. Classes are specialized the same way: `template <> class Box<bool> { ... } end class Box`.

### Type flags and SFINAE

A class template that inherits from [`std::true_type` or `std::false_type`](Documentation/Library/core.md#constants) answers a yes-or-no question about a type, and specializations change the answer for particular types. Its `value` is a `constexpr bool`.

When filling in a function template's parameter types or return type fails, that template is quietly left out of the call instead of being an error ("substitution failure is not an error", SFINAE). [`std::enable_if_t<condition, T>`](Documentation/Library/core.md#enable_if) is `T` when the condition is true and fails otherwise, so it switches overloads on and off:

```walnut
struct Point {
    int: x;
} end struct Point

template <typename T>
struct is_point inherits std::false_type {
} end struct is_point

template <>
struct is_point<Point> inherits std::true_type {
} end struct is_point

template <typename T>
function describe(T: value) -> std::enable_if_t<is_point<T>::value, string> {
    return "a point";
} end function describe

template <typename T>
function describe(T: value) -> std::enable_if_t<!is_point<T>::value, string> {
    return "something else";
} end function describe

function main() -> int {
    Point: p;
    static_assert(is_point<Point>::value && !is_point<int>::value, "flags");
    string: a = describe(p);
    string: b = describe(3);
    return 0;
} end function main
```

Here `a` is `"a point"` and `b` is `"something else"`. A [`requires` clause](#concepts) usually says the same thing more directly (`requires is_point<T>::value`), but `enable_if` works where a constraint can't go, such as inside a type.

### Concepts

A concept is a named requirement on a type. Its body can be:
- a `requires (params) { expressions; }` block, which checks that the expressions compile
- a type trait such as `std::traits::is_arithmetic<T>`, or another `constexpr bool` [variable template](#variable-templates)
- another concept
- any combination of these with `&&`, `||` and `!`

Use a concept in place of `typename`, or in a `requires` clause.

```walnut
template <typename T>
concept Addable = requires (T: a, T: b) { a + b; }

template <typename T>
concept Number = std::traits::is_arithmetic<T> && !std::traits::is_same<T, bool>

template <Addable T>
function twice(T: x) -> T {
    return x + x;
} end function twice

template <typename T>
requires Number<T> && std::traits::is_integer<T>
function half(T: x) -> T {
    return x / 2;
} end function half

function main() -> int {
    static_assert(Addable<string>, "strings can be added");
    static_assert(!Number<bool>, "bool isn't a number here");
    int: a = twice(21);
    string: b = twice<string>("ab");
    int: c = half(9);
    return 0;
} end function main
```

Here `a` is `42`, `b` is `"abab"` and `c` is `4`.

- A requirement can also check the result type: `{ x.size() } -> int;`.
- `typename T::name;` checks that a type has a member type, as in `template <typename U> concept HasDims = requires { typename U::dims; }`. The parameter list can be left out when nothing needs a value.
- A concept can take a parameter pack, and so can the parameters of a `requires` block: `template <typename F, typename... Args> concept CallableWith = requires (F&: f, Args&&...: args) { f(args...); }`. `CallableWith<F, int, string>` checks `f(an_int, a_string)`.
- Template parameters can have defaults: `template <typename A, typename B = A> concept AddableTo = requires (A: a, B: b) { a + b; }` makes `AddableTo<int>` mean `AddableTo<int, int>`.
- A `requires { ... }` block is a `bool` constant on its own too, without a concept around it: `static_assert(requires { typename std::traits::make_unsigned<int>; }, "...")`, `constexpr bool: ok = requires { ... };` and `if constexpr (requires (T: a) { a + a; })` all work. Outside a template it's worked out right away; inside one it's worked out for each type the template is used with. A name that doesn't exist anywhere inside the braces is still an error rather than `false`, so a typo doesn't quietly turn into `false`.
- A concept definition has no `;` after it.
- Calling a constrained template with a type that doesn't qualify names what failed, such as `Addable<P> is not satisfied` or `std::traits::is_integer<float> is not satisfied`.
- **The more constrained template wins.** When two templates fit a call equally well, the one whose constraints include all of the other's, and more, is picked, as in C++20:

  ```walnut
  template <typename T>
  function describe(T: v) -> string { return "anything"; } end function describe

  template <typename T>
  requires std::traits::is_integer<T>
  function describe(T: v) -> string { return "integer"; } end function describe
  ```

  `describe(3)` is `"integer"` and `describe(2.5)` is `"anything"`. A constraint counts as included when it's the same expression with the template parameters in the same positions (so `requires std::traits::is_integer<T>` in one template and `requires std::traits::is_integer<U>` in another, where `T` and `U` are each the first parameter, are the same), or when it comes from the same concept: `template <Whole U>`, where `concept Whole = Number<T> && std::traits::is_integer<T>`, beats `template <Number T>`. Walnut doesn't work out that one trait implies another, so `requires std::traits::is_integer<T>` and `requires std::traits::is_arithmetic<T>` are still an ambiguous call for an `int`; write the second as `requires std::traits::is_arithmetic<T> && !std::traits::is_integer<T>`, or build one from the other with a concept. A function that isn't a template still beats any template that fits as well. The same rule picks between operators, and between methods with `requires` lines (see [Constrained methods](#constrained-methods)).
- Ready-made concepts are in `std::concepts`, which every program has: `integer_type`, `floating_point`, `same_as`, `totally_ordered` and [others](Documentation/Library/core.md#stdconcepts). `template <std::concepts::integer_type T>` and `requires std::concepts::integer_type<T>` both work.

#### Constrained methods

A method or operator inside a class template can have its own `requires` line. The class can still be used with any type, but that one method only exists when the condition holds:

```walnut
template <typename T>
class Bag {
    std::collections::Vector<T>: items;
public:
    function add(self&, const T&: value) -> void {
        self.items.push_back(value);
    } end function add

    requires std::traits::has_operator<std::traits::op::less, T>
    function smallest(const self&) -> T {
        return std::algorithms::min_element(self.items);
    } end function smallest
} end class Bag
```

`Bag<Point>` works even when `Point` has no `<`, as long as `smallest` is never called. Calling it gives an error at your call, such as `constraints not satisfied for 'smallest': std::traits::has_operator<less, Point> is not satisfied`, instead of an error inside the class.

The `requires` line goes right before the method or operator it constrains, and can use the class's template parameters and anything a `requires` clause can. The standard library uses this throughout, so a missing operator or a wrong type is reported where you used it.

Two methods or operators can have the same parameters if their `requires` lines differ. Each type gets the ones whose conditions hold, and when several fit, the [more constrained](#concepts) one is called:

```walnut
template <typename T>
class Box {
public:
    T: item;

    function describe(const self&) -> string {
        return "a box";
    } end function describe

    requires std::traits::is_integer<T>
    function describe(const self&) -> string {
        return "a box of whole numbers";
    } end function describe
} end class Box
```

`Box<int>().describe()` is `"a box of whole numbers"`; for any other type it's `"a box"`.

### Hooks

A hook is a function template that lists the ways a type can support it, and uses the first way that works. It lets a library ask for "a `to_string()` method, or a `stringify()` method, or ..." without baking in one name, and it writes the check and the call from the same list, so they can't drift apart.

```walnut
template <typename T>
hook describe(const T&: value) -> string {
    value.describe();
    value.stringify();
    `${value}`;
} end hook describe

struct A {
    function describe(const self&) -> string { return "A"; } end function describe
} end struct A

struct B {
    function stringify(const self&) -> text { return `B`; } end function stringify
} end struct B

function main() -> int {
    string: a = describe(A());
    string: b = describe(B());
    string: c = describe(42);
    return 0;
} end function main
```

Here `a` is `"A"`, `b` is `"B"` and `c` is `"42"`.

- Each line in the body is one way: an expression ending in `;`, written with the hook's parameters. A call uses the first way, from the top, that compiles for its arguments. Ways are expressions, not statements, so there's no `return`.
- Each way's result is converted to the return type with `static_cast`, so a way that gives a `text` works for `-> string`. A hook needs a written return type; `-> void` makes one that returns nothing and just runs the way.
- **Your own overload comes first.** A hook is a template, so a plain function with the same name for your type beats it, as with any template. Put it in the hook's namespace, as in `namespace std::core { function to_string(const Point&: p) -> string { ... } end function to_string } end namespace std::core`.
- A hook is a constrained template, so it only takes arguments some way works for. Calling it with one that has none is an error that lists the ways it tried: `none of the hook's ways work for these arguments (it tries value.describe(), value.stringify())`. To check without calling, use a `requires` block: `requires (const T&: v) { describe(v); }`.
- A hook can have its own `requires` clause after its template parameters, which must hold as well, and modifiers such as `constexpr` before `hook`. It needs template parameters, since its ways are tried for each type it's used with.
- Writing operators in a way checks the operator itself: `a + b;` is a way that works when `a + b` compiles. `&&` and `||` inside a way are those operators too, not "and"/"or" between ways; separate ways go on separate lines.
- The library's own hooks: `std::core::to_string` tries `to_string()` and then `stringify()`; `std::core::hash` (used by unordered maps and sets) tries `hash()` and then `hash_code()`; and `std::core::contains_in` (what `x in items` calls) tries `contains(x)`, then `has(x)`, then a search with `==`.

**Operators in a hook.** A way is an ordinary expression, so an operator is written the way you'd use it: `a + b;` is a way that works when `a + b` compiles for the arguments *and* its result converts to the hook's return type. A binary operator needs both operands as parameters, as in `template <typename A, typename B> hook combine(const A&: a, const B&: b) -> string { a + b; a.join(b); }`. Since each way is one expression, `&&` and `||` inside a way are those operators (`a || b;` needs `||` to work on the arguments); to offer alternatives, put them on separate lines. A way whose result can't become the return type doesn't count: in `combine(1, 2)`, `a + b` is the `int` `3`, which can't become a `string`, so the next way is tried.

## Lambdas

A lambda is `[captures](parameters) -> return_type { body }`. The `-> return_type` is optional.

```walnut
function make_adder(int: n) -> function(int) -> int {
    return [n](int: x) -> int { return x + n; };
} end function make_adder

function main() -> int {
    int: base = 10;
    auto: add = [base](int: x) -> int { return x + base; };
    auto: grow = [&base]() -> void { base++; };
    auto: counter = [base]() mutable -> int { base++; return base; };
    auto: scaled = [factor = base * 3](int: x) -> int { return x * factor; };
    auto: same = [](auto: x) { return x; };
    grow();
    function(int) -> int: add5 = make_adder(5);
    int: a = add(1);
    int: c1 = counter();
    int: c2 = counter();
    int: s = scaled(2);
    string: word = same("str");
    int: seven = add5(2);
    int: negated = [](int: x) -> int { return -x; }(3);
    return 0;
} end function main
```

Here `base` ends as `11`, `a` is `11`, `c1` and `c2` are `11` and `12`, `s` is `60`, `word` is `"str"`, `seven` is `7` and `negated` is `-3`. `add`, `counter` and `scaled` copied `base` (or computed from it) when they were created, before `grow()` changed it.

**Captures**
- `[x]` copies `x` and `[&x]` refers to it.
- `[name = expression]` creates a new copy initialized from the expression.
- `[=]` copies everything used and `[&]` refers to everything used.
- `[this]` captures the current object.

**Other forms**
- `mutable` lets the lambda change its own copies; without it, changing a copied value is an error.
- An `auto:` parameter makes a generic lambda.
- Parameters can have default values and be [variadic](#variadic-parameters), as for functions. They become part of the lambda's [function type](#function-types), so they keep working when the lambda is copied, stored or passed to another function. Because of that, a lambda's default values have to be constants.

**Storing a lambda.** Keep it in an `auto:` variable, a `function(...) -> ...` variable, or a `var`. A `var` works only when the parameters and the result are types a `var` can hold.

## Coroutines

A function that returns `generator<T>` produces values one at a time with `co_yield`. Loop over it with `for ... in`. A bare `co_return;` (or `return;`) ends it early.

```walnut
function count_to(int: n) -> generator<int> {
    for (int: i = 1; i <= n; ++i) {
        co_yield i;
    }
} end function count_to

function compute(int: x) async -> int {
    return x * 10;
} end function compute

function chain(int: x) async -> int {
    int: a = await compute(x);
    return a + await compute(a);
} end function chain

function main() -> int {
    int: sum = 0;
    for (int: v in count_to(3)) {
        sum += v;
    }
    task<int>: t = chain(2);
    int: result = await t;
    return 0;
} end function main
```

Here `sum` is `6` and `result` is `220`.

**`async` functions**
- An `async` function returns `task<T>`; `async -> void` is allowed too.
- `await` (or `co_await`) waits for a task and gives its result. It can be used in any function, including `main`.
- A task starts running when it is awaited, not when it is created.
- `main` itself can't be `async`.

## Classes and structs

```walnut
class Counter {
    int: secret = 5;
public:
    int: value = 10;
    static int: instances = 0;
    mutable int: reads;
    constructor() {
        instances = instances + 1;
    }
    function get() const -> int {
        ++reads;
        return this->value + secret;
    } end function get
    function bump() -> Counter& {
        ++value;
        return *this;
    } end function bump
    static function count() -> int {
        return instances;
    } end function count
} end class Counter

struct Point {
    int: x = 1;
    int: y = 2;
} end struct Point

function main() -> int {
    Counter: c;
    c.bump().bump();
    int: got = c.get();
    int: made = Counter::count();
    Point: p = Point{7, 8};
    return 0;
} end function main
```

Here `got` is `17`, `c.reads` is `1`, `made` is `1`, and `p` is `{7, 8}`.

**Access**
- `class` members are `private` until an access section says otherwise. `struct` members are `public`.
- Sections are written `public:`, `private:` and `protected:`.
- A derived class can use its bases' `public` and `protected` members, but not their `private` ones.

**Members**
- A field can have a default value (`int: value = 10;`).
- `static` fields and methods belong to the class and are reached as `Counter::count()`.
- `const` after a method's parameters means it doesn't change the object. Calling a non-const method on a const object is an error.
- `mutable` fields can still change inside `const` methods.
- `lazy` fields are computed the first time they are read; see [Lazy fields](#lazy-fields).
- `this` is a pointer to the current object: use `this->x` and `*this`.
- `self` is the current object itself, the same as `*this`: `self.x`, `return self;`, and `self(x)` to call the object's own `operator(())`. In a `const` method it is `const`. A lambda that captures `[this]` can use `self` too.
- A method can also name its object as its first parameter, as in `function get(const self&) -> int`. See [Receivers](#receivers).

**Construction**
- `Point{7, 8}` sets the fields in order (aggregate initialization).
- `Counter: c;` uses the default constructor.
- `Box: b = Box(5);` calls a constructor.
- `Box: b = {5};` and `Box: b{5};` call a constructor with the values in the braces. A brace list can also be passed straight to a function or constructor (`draw({3, 4})`, `push_back({1, 2})`) or returned (`return {3, 4};`); it builds the parameter's (or return) type the same way. A non-`explicit` constructor that takes the values is used, or the fields are filled in order if the class has no constructors.
- A constructor whose only parameter is a [`std::initializer_list<T>`](Documentation/Library/core.md#stdinitializer_list) is chosen first for a brace list whose values all convert to `T`, as in C++: `Bag: b = {1, 2, 3};` passes all three values to it. Parentheses skip that rule, so `Bag: b(1, 2);` still calls a two-parameter constructor.

**Forward declaration.** `class Name;` declares a class before its definition. A class can only be named below its declaration or forward declaration, unless it is marked `hoist`; see [Declaration order](#declaration-order).

### Receivers

A method can say how it uses its object by taking a receiver as its first parameter, the way Rust's methods take `self`. The receiver is written on its own, with no type or name:

```walnut
class Counter {
public:
    int: value = 10;

    function get(const self&) -> int {
        return self.value;
    } end function get

    function bump(self&, int: by) -> Counter& {
        self.value += by;
        return self;
    } end function bump

    function plus_one(self) -> Counter {
        ++self.value;
        return self;
    } end function plus_one

    function take(self&&) -> int {
        return self.value * 2;
    } end function take
} end class Counter

function main() -> int {
    Counter: c;
    c.bump(5).bump(1);
    const Counter: k = c;
    Counter: d = k.plus_one();
    int: taken = Counter().take();
    return 0;
} end function main
```

Here `c.get()` is `16`, `d.get()` is `17` while `k` stays `16`, and `taken` is `20`.

| Receiver | What the method gets | In Rust | Can be called on |
|---|---|---|---|
| `const self&` | The object, read-only. The same as writing `const` after the parameters | `&self` | Any object, `const` or not |
| `self&` | The object, and it can change it | `&mut self` | Objects that aren't `const` |
| `self` | Its own copy of the object, which it can change freely; the caller's object is left as it was | `self` (but copied, not moved) | Any object |
| `const self` | Its own read-only copy | | Any object |
| `self&&` | The object, only when it's about to go away: a temporary such as `Counter()`, or `std::move(c)`. It can take the object's parts | `self` | Temporaries and moved objects |
| `final self&` | The object, and it can change its fields and call any method, but can't assign `self` as a whole; see [Final variables](#final-variables) | | Objects that aren't `const` |

- Inside a method with a receiver, the object's fields and methods are always reached through `self` (or `this->`): `self.value`, `self.helper()`. A bare `value` or `helper()` is an error that says what to write instead. `static` members are still written on their own or as `Counter::name`.
- A receiver says everything `const`, `&` and `&&` after the parameters would, so a method can't have both.
- With `self` or `const self`, `self` is the copy, so `this` (which points to the caller's object) is an error.
- Receivers are only for methods, including operators: `operator(+) function(const self&, const Vec2&: other) -> Vec2`. Free functions, `static` methods, constructors, destructors and lambdas can't have one.
- A method defined outside its class repeats the receiver: `function Vec2::length(const self&) -> float { ... } end function Vec2::length`.
- Methods without a receiver work as before. In [safe code](#safe-code), every method needs one.

### Lazy fields

A `lazy` field's initializer is a recipe instead of a starting value. It runs the first time the field is read, and the result is kept for later reads. `invalidate` throws the kept value away, so the next read runs the initializer again. This is for values that are expensive to work out and depend on other fields, such as a bounding box or a total:

```walnut
import module.io

class Mesh {
    float: width = 2.0;
    float: height = 3.0;
    int: computed = 0;

    function compute_area() -> float {
        ++computed;
        return width * height;
    } end function compute_area

public:
    lazy float: area = compute_area();

    function resize(float: w, float: h) -> void {
        width = w;
        height = h;
        invalidate area;
    } end function resize

    function times_computed() const -> int {
        return computed;
    } end function times_computed
} end class Mesh

function main() -> int {
    Mesh: m;
    std::io::println(m.area, " ", m.area, " ", m.times_computed());
    m.resize(4.0, 5.0);
    std::io::println(m.area, " ", m.times_computed());
    return 0;
} end function main
```

This prints `6 6 1` and then `20 2`: the area is worked out once, and again only after `resize` invalidates it.

- The field is read like any other (`m.area`), and `const` methods can read it too, because computing it doesn't count as changing the object.
- The initializer runs inside the object, so it can use the other fields and call the class's methods, `const` or not. It must be `= <expression>`, not a brace list.
- `invalidate a, b;` invalidates several fields. It can also name a field of another object, as in `invalidate other.area;`.
- Only the class itself (and its friends) can assign a lazy field or invalidate it, and from outside the class it reads as `const`, so `m.items.push_back(x)` is an error too. Assigning sets the value and marks it as computed, so the initializer won't run until the next `invalidate`.
- `public lazy` lets code outside the class assign and invalidate the field as well, as long as the object isn't `const`: `public lazy string: label = default_label();`.
- If the initializer throws, the field stays uncomputed and the next read tries again. If the initializer reads, assigns or invalidates its own field, the program stops with an error instead of looping forever.
- `lazy threadsafe` makes the field safe to read from several threads at once: one thread computes the value while the others wait for it, and assigning and invalidating wait their turn too. Plain `lazy` fields are for one thread at a time. A reference taken from a read (`float&: r = m.area;` inside the class) isn't protected from a later `invalidate`.
- Copying an object copies the computed value along with it, if there is one.
- Lazy fields are skipped by aggregate initialization (`Point{1.0, 2.0}` sets the other fields in order), by structured bindings and by the automatic `==`.
- A lazy field takes one byte more than the value it holds (rounded up to the value's alignment), to remember whether it has been computed.
- `static` fields, arrays, references and union fields can't be `lazy`. Globals, namespace variables and variables inside functions can; see [Lazy variables](#lazy-variables).

### Constructors and destructors

```walnut
class Base {
public:
    int: tag;
    constructor(int: t) : tag = t { }
} end class Base

class Rect inherits Base {
public:
    int: w;
    int: h;
    array[2] int: corner;
    constructor(int: a, int: b) : Base(100), w = a, h(b), corner{a, b} { }
    constructor(int: side) explicit : Rect(side, side) { }
    constructor() : Rect{1} { }
    destructor() {
        w = 0;
    }
} end class Rect

function main() -> int {
    Rect: r = Rect(2, 3);
    Rect: s = Rect(4);
    Rect: unit;
    int: area = r.w * r.h;
    return 0;
} end function main
```

Here `area` is `6`. `s` is a 4×4 rectangle and `unit` a 1×1 one, both with `tag` 100.

**The initializer list** comes after `:`. Each field (or base class) can be set three ways: `x = v`, `x(v)` or `x{a, b}`.

**Delegating constructors.** A constructor can hand all the work to another constructor of the same class by naming the class in its initializer list, as `Rect(side, side)` does above. That must be the only initializer, and a constructor can't hand off to itself.

**Template constructors.** A constructor can have its own template parameters, written with `template <...>` in front of it inside the class. Each call works out the parameters from its arguments, the same way a [function template](#function-templates) does, and the class can be a template too:

```walnut
template <typename T>
class Holder {
public:
    T: value;
    string: origin;

    template <typename U>
    constructor(U&&: input) : value(std::forward<U>(input)), origin("one value") { }

    template <typename A, typename B>
    constructor(const A&: a, const B&: b) : value(a + b), origin("two values") { }
} end class Holder

function main() -> int {
    string: name = "walnut";
    Holder<string>: copied(name);
    Holder<string>: moved(std::move(name));
    Holder<float>: sum(1, 2.5);
    return 0;
} end function main
```

Here `copied.value` is `"walnut"`, `moved.value` is `"walnut"` (and `name` was moved from), and `sum.value` is `3.5` with `sum.origin` set to `"two values"`. `U&&` is a forwarding reference (see [Copying and moving](#copying-and-moving)), so `copied` receives `name` as a `string&` and copies it, while `moved` receives a temporary and moves it.

- A template constructor has to be written inside its class with its body, and can't be `= default` or `= delete`.
- Like in C++, a template constructor is never used to copy or move: copying a `Holder<string>` from another one, or moving it, uses the class's own copy or move constructor even when the template would also fit, unless the template fits better (for example, a non-`const` lvalue passed to a `U&&` parameter).
- Declaring a template constructor takes away the automatic constructor with no arguments, the same as declaring any other constructor. Add `constructor() { }` if `Holder<int>: h;` should still work.

**Special forms**
- `constructor() = default;` asks for the compiler-generated version.
- `= delete;` forbids that constructor.
- `destructor() = default;` and `destructor() = delete;` work the same way.

**Destructors**
- The destructor runs when the object goes out of scope or is deleted. Objects are destroyed in the reverse order they were created.
- In a class with virtual methods, the destructor is virtual automatically.

**Every field must end up initialized.** For each constructor, Walnut checks fields that have no default value and aren't in the initializer list. It is an error if such a field:
- is a reference
- is `const`
- has a class type with no default constructor
- has a class type that can't be default-constructed because of its own fields

The base classes follow the same rule. A class with no default constructor also can't be created without arguments (`Holder: h;`).

```
member 'where' is never initialized, and 'Point' has no default constructor; initialize it in this constructor's initializer list
'Holder' cannot be default-constructed, because its member 'p' has no initializer and 'Point' has no default constructor
```

### Defining methods outside the class

A method can be declared in the class and defined later, outside it. The definition names the class with `::` and must match a declaration's parameters and `const`. `static`, `virtual` and the other qualifiers stay on the declaration.

```walnut
class Account {
    int: balance = 0;
public:
    function deposit(int: amount) -> Account&;
    function get() const -> int;
    static function opened_with(int: amount) -> Account;
} end class Account

function Account::deposit(int: amount) -> Account& {
    balance += amount;
    return *this;
} end function Account::deposit

function Account::get() const -> int {
    return balance;
} end function Account::get

function Account::opened_with(int: amount) -> Account {
    Account: a;
    a.balance = amount;
    return a;
} end function Account::opened_with

function main() -> int {
    Account: acc = Account::opened_with(10);
    acc.deposit(5).deposit(3);
    int: total = acc.get();
    return 0;
} end function main
```

Here `total` is `18`.

- A class inside a namespace is named in full: `function shapes::Circle::area() const -> int`.
- Defining a method that the class doesn't declare is an error, and so is defining one twice.
- Templates' methods are defined inside the class.

**Constructors, destructors and operators** can be defined outside the class the same way. Declare them in the class ending with `;`, then write the definition with the class's name right after the keyword:

```walnut
class Account {
    int: balance;
public:
    constructor(int: start);
    destructor();
    operator(+=) function(int: amount) -> Account&;
    operator(int) function() const;
} end class Account

constructor Account(int: start) : balance = start { }

destructor Account() {
    balance = 0;
}

operator(+=) function Account(int: amount) -> Account& {
    balance += amount;
    return *this;
}

operator(int) function Account() const {
    return balance;
}

function main() -> int {
    Account: acc(10);
    acc += 5;
    int: total = acc;
    return 0;
} end function main
```

Here `total` is `15`.

- The definition's parameters (and `const`, for operators) must match a declaration in the class. The initializer list (`: balance = start`) goes on the definition.
- A class in a namespace is named in full, as in `constructor bank::Account(int: start)`, or the definition goes inside `namespace bank { ... }` with just `constructor Account(...)`. Inside the parameters, the class can be named with or without its namespace.
- A constructor or destructor that is declared but never defined is an error.
- Friend operators aren't members, so they are defined like any free operator, without the class name.

## Copying and moving

The copy and move members are declared like this:

| Member | Declaration |
|---|---|
| Copy constructor | `constructor(const T&: other)` |
| Move constructor | `constructor(T&&: other)` |
| Copy assignment | `operator(=) function(const T&: other) -> T&` |
| Move assignment | `operator(=) function(T&&: other) -> T&` |

**What is generated**
- A class that declares none of them gets all four automatically, each copying or moving field by field.
- If you declare a move constructor, the class gets no copy constructor and no copy assignment. To move-assign, add an `operator(=)` that takes `T&&`.
- A deleted copy constructor also removes copy assignment.
- If the move constructor is deleted, moving falls back to copying.
- A class can't be copied or moved if one of its fields or its bases can't be.

```walnut
class Resource {
public:
    int: id;
    int: copies = 0;
    constructor(int: i) : id = i { }
    constructor(const Resource&: other) : id = other.id, copies = other.copies + 1 { }
    constructor(Resource&&: other) : id = other.id {
        other.id = -1;
    }
    operator(=) function(Resource&&: other) -> Resource& {
        id = other.id;
        other.id = -1;
        return *this;
    }
} end class Resource

function main() -> int {
    Resource: a = Resource(1);
    Resource: b = a;
    Resource: c = std::move(a);
    return 0;
} end function main
```

Here `b` is a copy (`b.copies` is `1`), `c` took `a`'s value (`c.id` is `1`), and `a.id` is now `-1`.

`std::move(x)` lets `x` be moved from; afterwards `x` is valid but its value is up to the move constructor. It comes from the [core library](Documentation/Library/core.md), and does the same as `static_cast<T&&>(x)`. Returning a local variable from a function moves it automatically.

When a function has both a `const T&` and a `T&&` overload, a temporary or a `std::move`d value goes to the `T&&` one and anything else to the `const T&` one, so `v.push_back(Thread(...))` moves a value that can't be copied.

**Forwarding references.** In a function template, a parameter written `T&&`, where `T` is that template's own type parameter, takes anything. Given a variable, `T` becomes a reference (`int&`, or `const int&` for a `const` variable) and the parameter is an lvalue reference to it; given a temporary, `T` is the plain type and the parameter is `T&&`. `static_cast<T&&>(value)` passes the argument on the way it came in:

```walnut
template <typename T>
function kind(T&&: value) -> string {
    if constexpr (std::traits::is_lvalue_ref<T>) then {
        return "variable";
    } else then {
        return "temporary";
    }
} end function kind

template <typename T>
function pass_on(T&&: value) -> string {
    return kind(static_cast<T&&>(value));
} end function pass_on

function main() -> int {
    int: n = 1;
    const int: c = 2;
    string: a = kind(n);
    string: b = kind(3);
    string: d = kind(c);
    string: e = pass_on(n);
    string: f = pass_on(4);
    return 0;
} end function main
```

Here `a`, `d` and `e` are `"variable"`, and `b` and `f` are `"temporary"`. When a `T&` overload and a forwarding `T&&` overload both fit a variable, the `T&` one is chosen.

`std::forward<T>(value)` from the [core library](Documentation/Library/core.md) does the same as `static_cast<T&&>(value)` and reads better: `pass_on` above could `return kind(std::forward<T>(value));`. A pack works too: `template <typename... Ts> function make(Ts&&...: args)` takes each argument as a forwarding reference.

A copy that isn't allowed is reported with the reason:

```
cannot copy 'NoCopy': its copy constructor is deleted
cannot copy 'Wrap': member 'n' of type 'NoCopy' cannot be copied, because its copy constructor is deleted
cannot copy 'MO': it has its own move constructor, so it gets no copy constructor
```

## Inheritance

```walnut
class Shape {
public:
    string: name;
    constructor(string: n) : name = n { }
    function area() const abstract -> int;
    function describe() const virtual -> string {
        return "shape " + name;
    } end function describe
} end class Shape

class Square inherits Shape {
public:
    int: side;
    constructor(int: s) : Shape("square"), side = s { }
    function area() const override -> int {
        return side * side;
    } end function area
    function describe() const override -> string {
        return Shape::describe() + "!";
    } end function describe
} end class Square

function main() -> int {
    Square: sq = Square(4);
    Shape*: p = &sq;
    int: area = p->area();
    string: text_of = p->describe();
    Square*: back = dynamic_cast<Square*>(p);
    return 0;
} end function main
```

Here `area` is `16`, `text_of` is `"shape square!"`, and `back` points to `sq`.

**The heading.** `class Square inherits Shape` names the base class; `extends` (or `inherit`) means the same thing. All bases are public.

**Virtual methods**
- `virtual` and `override` go after the parameter list.
- `abstract` marks a method that has no body here and must be implemented by subclasses. It implies `virtual`, ends with `;`, and can't be given a definition anywhere, inside or outside the class. A class with an abstract method can't be created, and neither can a subclass that doesn't implement it.
- A `virtual` method with no body that is never defined is abstract too, but the compiler warns about it, because it may be a forgotten definition. Write `abstract` to say it's on purpose.
- Only methods can be abstract, not constructors, destructors or operators.
- `override` on a method that doesn't override anything is an error.

**Calling the base.** `Base::method()` calls a base class's version.

**Casting down.** `dynamic_cast` and `as` need a class with at least one virtual method.

**How virtual methods are compiled.** When Walnut builds a program, it sees every class in it, so it doesn't need C++ virtual tables:

- Each object keeps a small type tag where C++ would keep its virtual table pointer, so objects are the same size.
- A virtual call becomes a `switch` on that tag that calls the right override directly. The C++ compiler can inline it, which a virtual table call blocks. With small methods this is often more than twice as fast. Big method bodies inlined into a hot loop can make it a little slower instead.
- `dynamic_cast`, `is`, `as`, deleting through a base pointer (including from `UniquePtr<Base>`), and calls from constructors and destructors work the same as before.
- Some classes keep C++ virtual tables: class templates, classes from the standard library or a linked library, classes with two bases that have virtual methods, classes with their own `new` or `delete`, classes whose virtual methods are templates or take variadic parameters, and classes cast to or from an unrelated class. Each of these that nothing inherits from is marked `final` in the generated C++, and so is each virtual method that nothing overrides, so the C++ compiler can call them directly too.
- Object files and libraries (`-c`, `--static`, `--shared`) keep virtual tables, because a program that links them can add subclasses. `--virtual-tables` keeps them everywhere.

### Multiple inheritance

A class can have several bases, separated by commas. Each base gets its own entry in the initializer list.

```walnut
class Named {
public:
    string: name;
    constructor(string: n) : name = n { }
} end class Named

class Sized {
public:
    int: size;
    constructor(int: s) : size = s { }
    function grow() -> void { size++; } end function grow
} end class Sized

class Crate inherits Named, Sized {
public:
    constructor(string: n, int: s) : Named(n), Sized(s) { }
} end class Crate

function main() -> int {
    Crate: c = Crate("crate", 3);
    c.grow();
    Sized*: as_sized = &c;
    int: size = as_sized->size;
    return 0;
} end function main
```

Here `size` is `4`.

**Ambiguous names.** If two bases both provide a member with the same name, using that name is an error until the class declares its own member of that name to decide which one it means. The same happens when one base is reached twice through different parents (a "diamond"): the class then holds two separate copies of that base.

```
'x' is ambiguous in 'C': it is inherited from 'A' and 'B'; declare 'x' in this class to decide which one it means
```

**Naming a base's member.** `obj.Base::member` (or `ptr->Base::member`) uses the member as `Base` declares it. For a method, this calls `Base`'s version directly, even if it is `virtual` and the object's class overrides it. It also picks one of two inherited members with the same name.

```walnut
class Animal {
public:
    int: legs = 4;
    function speak() const virtual -> string {
        return "...";
    } end function speak
} end class Animal

class Dog inherits Animal {
public:
    int: legs = 3;
    function speak() const override -> string {
        return "woof";
    } end function speak
} end class Dog

function main() -> int {
    Dog: d;
    string: own = d.speak();
    string: base = d.Animal::speak();
    int: dog_legs = d.legs;
    int: animal_legs = d.Animal::legs;
    return 0;
} end function main
```

Here `own` is `"woof"`, `base` is `"..."`, `dog_legs` is `3` and `animal_legs` is `4`. Naming a class that isn't the object's class or one of its bases is an error. Inside a method, `Base::member` without an object does the same for `this`.

### Friends and nested types

```walnut
class Vault {
    int: secret = 42;
public:
    friend function peek(const Vault&: v) -> int;
    enum Mode { Open, Closed }
    class Key {
    public:
        int: code = 7;
    } end class Key
    Mode: mode = Mode::Closed;
    template <typename T>
    function scaled(T: k) const -> T {
        return k * 2;
    } end function scaled
} end class Vault

function peek(const Vault&: v) -> int {
    return v.secret;
} end function peek

function main() -> int {
    Vault: v;
    Vault::Key: k;
    int: secret = peek(v);
    bool: closed = v.mode == Vault::Mode::Closed;
    float: doubled = v.scaled(1.25);
    return 0;
} end function main
```

Here `secret` is `42`, `k.code` is `7`, `closed` is `true` and `doubled` is `2.5`.

**Friends.** `friend function f(...)`, `friend operator(...) function(...)` and `friend class C;` give access to private members. A friend function or operator can be defined right where it is declared; see [Stream operators](#stream-operators) for a friend `<<`.

**Defining a friend inside the class.** A friend defined in the class body is not a member. It belongs to the scope around the class: the namespace (call it as `shapes::f(...)` from outside), or the function body for a class declared inside a function. This works in class templates too:

```walnut
template <typename T>
class Box {
    T: v;
public:
    constructor(T: x) : v = x { }
    friend function get(const Box&: b) -> T {
        return b.v;
    } end function get
    friend operator(+) function(const Box&: a, const Box&: b) -> Box {
        return Box(a.v + b.v);
    }
} end class Box

function main() -> int {
    Box<int>: sum = Box<int>(2) + Box<int>(5);
    int: seven = get(sum);
    string: hi = get(Box<string>("hi"));

    struct Counter {
        int: n = 0;
        friend function bump(Counter&: c) -> int {
            ++c.n;
            return c.n;
        } end function bump
    } end struct Counter

    Counter: c;
    bump(c);
    int: two = bump(c);
    return 0;
} end function main
```

Here `seven` is `7`, `hi` is `"hi"` and `two` is `2`.

- In a class template, the class's own name without arguments (`Box`) means the current type (`Box<T>`), as it does in the class's methods. The friend becomes a function template over the class's template parameters, so `get` works for every `Box<T>`, and its arguments must let `T` be worked out from the call: `get(sum)` finds `T` from `sum`.
- A friend that is itself a template (`template <typename U> friend function ...`) can be defined in the class as well.
- Inside the friend's body, names are looked up in the class first, as in a method: nested types such as `Mode`, static members and the class's own name work without `Box::`. Members that need an object (fields and non-static methods) must be reached through a parameter, as in `b.v`, because a friend has no `this`.
- A friend can be defined inside a nested class (a class inside another class) too, and is then called as if it were declared after the outer class. The exception is a class nested inside a class template: there, declare the friend in the class and define it after the outer class.

**Nested types.** Classes and enums can be declared inside a class and are named as `Outer::Inner`.

**Member templates.** Methods can be templates.

## Interfaces

An interface lists methods that a class promises to have. Some of them can have a body, which a class gets for free unless it writes its own. A class names its interfaces with `implements`:

```walnut
import module.io

interface Shape {
    function area(const self&) -> int;
    function name(const self&) -> string;

    function describe(const self&) -> string {
        return self.name() + " with area " + self.area().to_string();
    } end function describe
} end interface Shape

class Square implements Shape {
public:
    int: side = 3;
    function area(const self&) -> int { return self.side * self.side; } end function area
    function name(const self&) -> string { return "square"; } end function name
} end class Square

class Circle implements Shape {
public:
    int: r = 2;
    function area(const self&) -> int { return 3 * self.r * self.r; } end function area
    function name(const self&) -> string { return "circle"; } end function name
    function describe(const self&) -> string { return "a circle"; } end function describe
} end class Circle

template <Shape T>
function total(const T&: a, const T&: b) -> int {
    return a.area() + b.area();
} end function total

function show(dyn Shape: s) -> void {
    std::io::println(s.describe());
} end function show

function main() -> int {
    Square: sq;
    Circle: ci;
    int: both = total(sq, sq);
    show(sq);
    show(ci);
    return 0;
} end function main
```

Here `both` is `18`, and the program prints `square with area 9` and `a circle`.

**Declaring an interface**
- An interface holds only methods. A method that ends with `;` is required. A method with a body is a default.
- Every method needs a written return type (`-> int`, `-> void`), because `dyn` calls it without seeing the class.
- The receiver says how the method uses the object, as for [receivers](#receivers): `const self&` only reads it, `self&` can change it.
- Interface methods are all public. They can't be `static`, `virtual`, templates or operators, can't take variadic parameters, and can't be overloaded, so each name appears once.
- `interface Solid extends Shape, Named` builds on other interfaces. `Solid` has their methods too, and a class that implements `Solid` also implements `Shape` and `Named`. A method from a base can be listed again with the same parameters and return type, for example to give it a default.
- An interface is declared at file or namespace level, and closes with `end interface Name`. It can't be a template yet.

**Implementing an interface**
- `class Name implements A, B` goes after `inherits` when the class has bases: `class Square inherits Base implements Shape`. Structs can implement interfaces too.
- Each required method has to be there, public, with the same parameters and return type. A method the interface promises only reads the object (`const self&`) has to be `const` in the class too. A method the interface lets change the object can be either. The compiler names what is missing or different:

  ```
  'Bad' doesn't fit interface 'Shape': its 'area' returns 'long int', but the interface needs 'int'
  ```

- A default the class doesn't write itself is copied into the class and checked there, so `self.area()` calls the class's own `area`. Write names from the interface's namespace in full inside a default, since the default is checked where the class is.
- A class that writes its own method with the same name as a default replaces it. So does a method the class inherits from a base class.
- If two interfaces give a class two different defaults with the same name, the class has to write its own.
- A class that inherits from a class that implements an interface implements it too.
- A C++ class in an extern block can't implement an interface yet. Wrap it in a Walnut class that holds it.

**Using an interface in templates.** The interface's name is also a [concept](#concepts) that is `true` for every class that implements it: `template <Shape T>`, `requires Shape<T>` and `static_assert(Shape<Square>, "...")` all work. A template is compiled for each class it's used with, so the calls go straight to that class's methods and can be inlined.

**`dyn`.** `dyn Shape` holds any object whose class implements `Shape`, and calls its methods:

```walnut
interface Counter {
    function get(const self&) -> int;
    function add(self&, int: by) -> void;
} end interface Counter

struct Tally implements Counter {
    int: n = 0;
    function get(const self&) -> int { return self.n; } end function get
    function add(self&, int: by) -> void { self.n += by; } end function add
} end struct Tally

function main() -> int {
    Tally: t;
    dyn Counter: c = t;
    c.add(5);
    array[2] dyn Counter: both = {t, c};
    both[1].add(1);
    int: n = t.get();
    return 0;
} end function main
```

Here `n` is `6`: `c` and `both[1]` both point at `t`.

- A `dyn` points at the object; it doesn't copy it. It is the size of a pointer and a small number, and copying it copies the pointer, as a reference would. The object has to outlive it.
- It is made from a variable or another lvalue. A temporary such as `Tally()` is an error, because it would be gone after the line.
- A `const` object can only go into a `dyn` whose methods are all `const self&`, so nothing can change it through the `dyn`.
- A `dyn Solid` converts to a `dyn Shape` when `Solid` extends `Shape`, and `dyn Shape` counts as a `Shape` for templates.
- A class doesn't change when it implements an interface: it gets no virtual table pointer, and its objects keep their size. Walnut sees every class the program puts into a `dyn`, so a call through `dyn` is a `switch` on that small number that calls the class's method directly, which the C++ compiler can inline, the same as [virtual methods](#inheritance).
- A `dyn` made with no object (`dyn Shape: s;`) points at nothing, and calling a method on it stops the program.
- Importing an interface by name (`import Shape from "shapes.wal"`) also brings in `dyn Shape`.

## Operator overloading

An operator is written `operator(symbol) function(parameters) -> result { ... }`. Write it inside a class to make it a member, or at file or namespace level to make it a free function.

**Overloadable operators**
- Arithmetic: `+ - * / % ** ++ --`
- Comparison and logic: `== != < > <= >= && || !`
- Bitwise: `& | ^ ~ << >>`
- Assignment: `= += -= *= /= %= **= &= |= ^= <<= >>=`
- Access and calls: `[] () ->`
- Allocation: `new delete new[] delete[]`

**How many parameters**
- A member takes one parameter fewer than a free function. The left operand is the object itself.
- Postfix `++` and `--` take an extra `int` parameter that isn't used.

**Member-only operators.** `=`, `[]`, `()`, `->` and conversions must be members.

**Deleting.** `= delete;` forbids an operator for that type.

**At least one user type.** A free operator needs at least one parameter that is a class, struct, union or enum. An overload that only uses built-in types, such as `operator(+) function(int: a, int: b)`, would change how the language itself behaves, so it is an error. `new` and `delete` are the exception.

```walnut
class Vec {
public:
    int: x;
    int: y;
    constructor(int: a, int: b) : x = a, y = b { }
    operator(+) function(const Vec&: o) const -> Vec {
        return Vec(x + o.x, y + o.y);
    }
    operator(+=) function(const Vec&: o) -> Vec& {
        x += o.x;
        y += o.y;
        return *this;
    }
    operator([]) function(int: i) -> int& {
        if (i == 0) then {
            return x;
        }
        return y;
    }
    operator(()) function(int: k) const -> int {
        return (x + y) * k;
    }
} end class Vec

operator(-) function(const Vec&: v) -> Vec {
    return Vec(-v.x, -v.y);
}

function main() -> int {
    Vec: a = Vec(1, 2);
    Vec: b = a + Vec(3, 4);
    b += a;
    b[0] = 10;
    Vec: n = -b;
    int: called = b(2);
    bool: same = a == Vec(1, 2);
    return 0;
} end function main
```

Here `b` is `{10, 8}`, `n` is `{-10, -8}`, `called` is `36` and `same` is `true`.

**Templates.** A free operator can be a template. Its template arguments are worked out from the operands, as for a function call:

```walnut
struct Vec {
    int: x;
    int: y;
} end struct Vec

template <typename T>
operator(*) function(T: k, const Vec&: v) -> Vec {
    return Vec{v.x * k, v.y * k};
}

function main() -> int {
    Vec: v = Vec{1, 2};
    Vec: a = 3 * v;
    return 0;
} end function main
```

Here `a` is `{3, 6}`. Operators declared inside a class can be templates the same way, and every operator except conversions can be one:

```walnut
class Grid {
public:
    int: base = 10;
    template <typename T>
    operator([]) function(T: i) const -> int {
        return base + static_cast<int>(i);
    }
} end class Grid

function main() -> int {
    Grid: g;
    int: a = g[2];
    int: b = g[2.5];
    return 0;
} end function main
```

Here `a` is `12` and `b` is `12`. When a template and an ordinary function match equally well, the ordinary one is used.

A template `++`, `--` or `->` declared inside a class has no operand to work its template arguments out from, so its template parameters need default values (`template <typename T = int>`). A free template `++` or `--` gets them from its operand, as in `template <typename T> operator(++) function(Box<T>&: b) -> Box<T>&`.

### Smart pointers with operator(->)

`operator(->)` makes a class usable like a pointer. It returns a pointer, or another object that has its own `operator(->)`, and `obj->member` follows it.

```walnut
class Engine {
public:
    int: power = 300;
} end class Engine

class Handle {
public:
    Engine*: target;
    operator(->) function() -> Engine* {
        return target;
    }
} end class Handle

function main() -> int {
    Engine: e;
    Handle: h;
    h.target = &e;
    h->power = 350;
    return 0;
} end function main
```

At the end `e.power` is `350`.

### Custom allocation

A class can replace how `new` and `delete` get memory by defining `static operator(new)` and `static operator(delete)`. `operator(new)` receives the number of bytes and returns the memory as a `void*`. `operator(delete)` receives that memory back. The object is constructed in the memory, and destroyed before the memory is handed back.

```walnut
class Pooled {
public:
    int: value;
    static array[64] long int: storage;
    static int: live = 0;
    constructor(int: v) : value = v { }
    static operator(new) function(long int: bytes) -> void* {
        ++live;
        return reinterpret_cast<void*>(&storage[0]);
    }
    static operator(delete) function(void*: memory) -> void {
        --live;
    }
} end class Pooled

function main() -> int {
    Pooled*: p = new Pooled(3);
    int: during = Pooled::live;
    delete p;
    int: after = Pooled::live;
    return 0;
} end function main
```

Here `during` is `1` and `after` is `0`.

- `operator(new[])` and `operator(delete[])` do the same for `new T[n]` and `delete[] p`. Every element is constructed and later destroyed, in reverse order.
- A class that defines `operator(new)` must also define `operator(delete)`, and the same for the array forms, because memory from one has to go back to the other.

### Stream operators

The [io library](Documentation/Library/io.md) has C++-style streams: `std::io::cout`, `std::io::cin`, files, string streams and the rest. `<<` writes to an `ostream` and `>>` reads from an `istream`, and both are already defined for the built-in types.

A type of your own adds `<<` and `>>` with an operator that takes the stream as its first parameter and returns it, so calls chain. The operator can be a free function, or a `friend` declared inside the class when it needs private members. Write it for `std::io::ostream&` and `std::io::istream&`, and it works on every stream: `cout`, files, string streams and so on.

```walnut
import module.io

struct Point {
    int: x;
    int: y;
} end struct Point

operator(<<) function(std::io::ostream&: out, const Point&: p) -> std::io::ostream& {
    return out << "(" << p.x << ", " << p.y << ")";
}

operator(>>) function(std::io::istream&: input, Point&: p) -> std::io::istream& {
    return input >> p.x >> p.y;
}

class Money {
    long int: cents;
public:
    constructor(long int: c) : cents = c { }
    friend operator(<<) function(std::io::ostream&: out, const Money&: m) -> std::io::ostream& {
        return out << "$" << m.cents / 100 << "." << std::io::setw(2) << std::io::setfill('0') << m.cents % 100;
    }
} end class Money

function main() -> int {
    std::io::istringstream: source = std::io::istringstream("3 4");
    Point: p;
    source >> p;
    std::io::cout << "point " << p << ", price " << Money(1205) << std::io::endl;
    return 0;
} end function main
```

This prints `point (3, 4), price $12.05`.

- A friend operator has the same parameters as a free one. It is not a member, so it doesn't take the class as `this`.
- `>>` takes the target by non-const reference. If reading fails, the stream's `failbit` is set and `if (stream)` is `false`.

### Conversion operators

`operator(T) function() const { ... }` lets a class convert to `T`. It has no `->`, because the type is in its name. Add `explicit` after `const` to allow the conversion only through `static_cast`.

```walnut
class Meters {
public:
    int: v;
    constructor(int: x) : v = x { }
    operator(int) function() const explicit {
        return v;
    }
    operator(string) function() const {
        return "M";
    }
} end class Meters

function main() -> int {
    Meters: m = Meters(8);
    string: label = m;
    int: raw = static_cast<int>(m);
    return 0;
} end function main
```

Here `label` is `"M"` and `raw` is `8`.

**Conversion templates.** A conversion operator can be a template, which lets one operator cover many target types. The template parameter is worked out from the type being converted to:

```walnut
class Num {
public:
    long int: v = 42;
    template <typename T>
    requires std::traits::is_arithmetic<T>
    operator(T) function() const {
        return static_cast<T>(v);
    }
} end class Num

function main() -> int {
    Num: n;
    int: i = static_cast<int>(n);
    double: d = n;
    short int: s = static_cast<short int>(n);
    return 0;
} end function main
```

Here `i`, `d` and `s` are all `42`.

- The pattern can be more than a bare `T`, as in `operator(T*)`, which only matches pointer types.
- A conversion operator that isn't a template wins over a template that converts to the same type.
- `requires` limits which types the template accepts, as on any template.

**Moving conversions.** `&&` after the empty parameter list, as in `operator(Box<U>) function() && { ... }`, marks a conversion that takes the object over, the way [`UniquePtr`](Documentation/Library/memory.md#uniqueptr) moves its pointer into a `UniquePtr` of a base class. It is only used on a value that is being moved or thrown away anyway: a temporary such as a function's result, or `std::move(x)`. Converting a named variable without `std::move` is an error that says to add it.

### Generated comparisons

You rarely need to write every comparison operator:
- `==` and `!=` come from each other, so writing either one gives both.
- `<`, `>`, `<=` and `>=` come from each other, so writing only `<` gives all four.
- `==` is tried in both operand orders.

If a class has neither `==` nor `!=`, Walnut generates an `==` that compares the base classes and every non-static field in order. That needs every field to be comparable itself. If one isn't, the error says which field and why:

```
'Outer' has no '==' operator, and one cannot be generated: member 'h' of type 'HasU' cannot be compared with '==', because member 'u' of type 'U' cannot be compared with '==', because unions cannot be compared member by member
```

`<` and the other ordering operators are never generated automatically.

### Extending traits for your types

A [type trait](#type-operations-and-traits) or type operation can be told how to treat a type of your own, so that your number types behave like the built-in ones in templates. Each one that can be changed has a struct of the same name in `std::traits::extend`, and you specialize it for your type. That works the same for a type you wrote and one you didn't.

- A yes/no trait (`is_integer`, `is_float` and the rest) inherits `std::true_type` or `std::false_type`.
- A number trait (`float_bits`, `integer_rank` and the rest) has a `static constexpr` `value`.
- A type operation (`make_unsigned`, `promote`, `common_type` and the rest) has a `using type`.

```walnut
class Fixed {
public:
    int: raw;
} end class Fixed

template <>
struct std::traits::extend::is_arithmetic<Fixed> inherits std::true_type {
} end struct std::traits::extend::is_arithmetic

template <>
struct std::traits::extend::float_rank<Fixed> {
    static constexpr unsigned int: value = 1;
} end struct std::traits::extend::float_rank

template <>
struct std::traits::extend::promote<Fixed> {
    using type = double;
} end struct std::traits::extend::promote

template <>
struct std::traits::extend::common_type<Fixed, int> {
    using type = Fixed;
} end struct std::traits::extend::common_type

function main() -> int {
    static_assert(std::traits::is_arithmetic<Fixed>, "Fixed counts as arithmetic");
    static_assert(!std::traits::is_integer<Fixed>, "but not as an integer");
    static_assert(std::traits::float_rank<Fixed> == 1, "ranked like short float");
    static_assert(std::traits::is_same<std::traits::promote<Fixed>, double>, "promotes to double");
    return 0;
} end function main
```

- A specialization can be written anywhere with the full name, as above, or inside `namespace std::traits::extend { ... }` with the short one.
- A class template is covered with a partial specialization: `template <typename T> struct std::traits::extend::is_arithmetic<Fixed<T>> inherits std::true_type { }`.
- The traits built on top follow, so `is_number` is `true` for `Fixed` because `is_arithmetic` is, and `float_traits<T>` is built from the number traits.
- A class can't change a trait from inside itself: `operator(is_integer)` and the like are an error that shows the struct to write instead.

The full list, and how a missing answer behaves, is in [Extending a trait](Documentation/Library/core.md#extending-a-trait). The traits that describe the compiler's own types (`is_hardware`, `is_builtin_integer`, `is_builtin_float`), the ones that try the code (`has_operator`, `is_callable`, `can_for_each`), and the purely structural type operations (`discard_ref`, `add_pointer`, `decay` and the like) can't be changed.

## Compile-time code

**`constexpr` functions** can run while compiling, and `constexpr` variables must be computed then. **`consteval` functions** must always run at compile time.

**`static_assert(condition, "message")`** stops compilation when the condition is false. The message is required.

**What runs while compiling.** A `constexpr` function can use variables, `if`, every loop (`for`, `for ... in`, `while`, `do ... while`), `switch`, labelled `break` and `continue`, `repeat`, `goto` and `label`, and [exceptions](#exceptions-while-compiling). One evaluation can take at most 1,000,000 steps, which stops a loop that never ends.

**`if constexpr`** keeps only the branch whose condition is true, so the other branches may contain code that wouldn't compile for this type.

**Random values while compiling.** `std::random`'s functions work here too: `constexpr int: roll = std::random::random_int(1, 6);` picks a number with a cryptographically secure generator while compiling and builds it into the program. See [random](Documentation/Library/random.md#while-compiling).

```walnut
constexpr function fib(int: n) -> int {
    if (n < 2) then {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
} end function fib

static_assert(fib(10) == 55, "fib(10) should be 55");

template <typename T>
function kind(T: value) -> string {
    if constexpr (std::traits::is_integer<T>) then {
        return "integer";
    } else if constexpr (std::traits::is_string<T>) then {
        return "string";
    } else then {
        return "other";
    }
} end function kind

function main() -> int {
    constexpr int: f = fib(12);
    string: a = kind(1);
    string: b = kind("s");
    string: c = kind(1.5);
    return 0;
} end function main
```

Here `f` is `144`, and `a`, `b` and `c` are `"integer"`, `"string"` and `"other"`.

**What can be computed.** Integers, floats, `bool`, `char`, `string` and `text` can all be constants. Strings can be joined with `+` and compared with `==`, `!=`, `<`, `>`, `<=` and `>=` while compiling:

```walnut
constexpr string: first = "wal";
constexpr string: whole = first + "nut";
static_assert(whole == "walnut", "joined at compile time");
static_assert("apple" < "pear", "compared at compile time");
```

**Structs, classes, unions, arrays and enums** can be constants too. A `constexpr` variable of one of these types is worked out while compiling, and its fields and elements can be read anywhere a constant is needed: `static_assert`, `if constexpr`, array sizes and template arguments.

```walnut
enum Flags : unsigned short int { Read = 1, Write = 2, Exec = 4 }

struct Vec2 {
    int: x = 0;
    int: y = 0;
    constexpr operator(+) function(const Vec2&: o) const -> Vec2 {
        return Vec2{x + o.x, y + o.y};
    }
    constexpr function length2() const -> int {
        return x * x + y * y;
    } end function length2
    constexpr function scale(int: k) -> void {
        x *= k;
        y *= k;
    } end function scale
} end struct Vec2

class Rect {
public:
    int: w;
    int: h;
    constexpr constructor(int: a, int: b) : w = a, h = b { }
    constexpr function area() const -> int {
        return w * h;
    } end function area
} end class Rect

constexpr function path() -> array[3] Vec2 {
    array[3] Vec2: steps = {Vec2{1, 2}, Vec2{3, 4}};
    steps[2] = steps[0] + steps[1];
    steps[2].scale(2);
    for (Vec2&: s in steps) {
        s.x += 1;
    }
    return steps;
} end function path

constexpr Vec2: start{3, 4};
constexpr Rect: room = Rect(4, 5);
constexpr array[3] Vec2: route = path();
constexpr Flags: rw = Flags::Read | Flags::Write;

static_assert(start.length2() == 25, "a method");
static_assert(room.area() == 20, "a constructor");
static_assert(route[2].x == 9 && route[2].y == 12, "changed inside a constexpr function");
static_assert(static_cast<int>(rw) == 3, "enums are numbers");

function main() -> int {
    array[room.area()] int: cells;
    static_assert(countof(cells) == 20, "the size was worked out while compiling");
    return 0;
} end function main
```

Here `route` is `{2, 2}`, `{4, 4}` and `{9, 12}`, and `cells` has 20 elements.

- **What has to be `constexpr`.** Every constructor, method and operator that runs while compiling needs `constexpr`, as in C++. Filling the fields in order (`Vec2{3, 4}`), default values of fields and `= default` constructors need nothing extra. A `constexpr` variable whose value can't be worked out is an error that says why.
- **Changing values.** Inside a `constexpr` function, fields and elements can be changed: `=`, `+=` and the other assignment operators, `++` and `--`, methods that change their object, `&` reference parameters, and `for (T&: v in array)` loops. A `constexpr` variable itself never changes.
- **Inheritance.** Base classes, base constructors in the initializer list and delegating constructors all work. A call uses the declared type, so a `virtual` method isn't dispatched to an override while compiling.
- **Enums** are their underlying numbers. `static_cast` between an enum and an integer works while compiling, and so do `|`, `&` and `^` on flag enums.
- **Unions** remember which member holds a value. Reading a different member while compiling is an error, and so is reading past the end of an array.
- **Math.** `std::math`'s `abs`, `floor`, `ceiling`, `round`, `trunc`, `sqrt`, `cbrt`, `exp`, `ln`, `log2`, `log10`, `sin`, `cos`, `tan`, `sinh`, `cosh`, `tanh`, `pow` and `fmod` work while compiling, with the same result the program gets. That's what lets [units](Documentation/Library/units.md#while-compiling) values be `constexpr`.
- **Random values.** A `constexpr` struct or array made with `std::random` keeps the values picked while compiling, so the program sees the same values `static_assert` did. Its type can't have constructors, virtual methods or be a union, because the values are written into the program field by field.
- **What doesn't run while compiling:** pointers and `new`, lambdas, catching exceptions, input and output, and methods on built-in values such as `s.length()`. A `throw` is fine as long as it isn't reached. `switch`, loops and `if` all work.
- **The standard library.** The parts of `core`, `math`, `linalg`, `colors`, `time`, `units`, `constants`, `combinatorics`, `optional`, `statistics` and `integration` that work on plain values are `constexpr`: vectors, colors, durations, unit conversions, counting functions and so on. Collections, strings, files, threads and anything else that uses native code only run in the program.
- **Errors say why.** When something isn't a constant, the error names the first part that can't run while compiling and where it is, such as `'load_table' isn't constexpr (main.wal:12)`.
- **Constants are worked out the way the program would.** Each number literal is rounded to its type, and each `+`, `-`, `*`, `/` and `**` is rounded in its type, so a constant has exactly the same value as the same calculation done while the program runs.

### Exceptions while compiling

`throw`, `try`, `catch`, `finally` and `throw;` work inside `constexpr` and `consteval` functions too. An exception caught while compiling is handled as it would be at run time. One that isn't caught stops the compilation, and the error shows what was thrown:

```walnut
class bad_value {
public:
    string: message;
    constexpr constructor(string: m) : message = m { }
} end class bad_value

constexpr function half(int: x) -> int {
    if (x % 2 != 0) then {
        throw bad_value("odd number");
    }
    return x / 2;
} end function half

constexpr function half_or(int: x, int: fallback) -> int {
    try {
        return half(x);
    } catch (const bad_value&: e) {
        return fallback;
    }
} end function half_or

function main() -> int {
    static_assert(half_or(8, -1) == 4, "8 halves");
    static_assert(half_or(7, -1) == -1, "7 doesn't");
    return 0;
} end function main
```

`constexpr int: h = half(7);` is an error: `constant evaluation threw 'bad_value': "odd number"`.

- The same exception classes work in both places: a class with a `constexpr` constructor, such as those in `std::errors`, can be thrown while compiling. When it has a `string` field named `message`, the error shows it.
- A `catch` matches the same way as at run time: the exact type, a base class of it, or `...`. A `string` thrown while compiling is caught by `catch (string: s)`.
- The same function can throw while compiling and at run time; nothing has to be written twice.

## Type operations and traits

Type operations and traits are evaluated at compile time. Type operations produce a type and are [alias templates](#alias-templates) in `std::traits`, such as `std::traits::discard_ref<T>`. Traits produce a value and are [variable templates](#variable-templates) in `std::traits`, such as `std::traits::is_integer<T>`. `typeof`, `decltype`, `discard_const`, `sizeof`, `alignof`, `countof` and `typeid` are operators of the language, and `typeof(value)` turns a value into its type.

### Size, count and names

| Query | Result |
|---|---|
| `sizeof(T or value)` | Size in bytes. Types without a fixed size, such as `string` and `var`, are an error |
| `alignof(T)` | Alignment in bytes |
| `countof(x)` | The number of elements of an array, characters of a string, enumerators of an enum, or arguments in a variadic pack |
| `typeid(T or value)` | The type's name as a `string`, such as `"long int"` or `"Point"`. For a `var`, it is the type of the value it holds right now |

```walnut
struct Point {
    int: x;
} end struct Point

function main() -> int {
    const int: c = 1;
    Point: p;
    var d = 2.5;
    string: a = typeid(c);
    string: b = typeid(long int);
    string: e = typeid(p);
    string: f = typeid(d);
    bool: same = typeid(c) == typeid(int);
    return 0;
} end function main
```

Here `a` is `"int"`, `b` is `"long int"`, `e` is `"Point"`, `f` is `"float"` and `same` is `true`.

`typeof(x)` and `decltype(x)` name types, so they go wherever a type is written (`typeof(x): copy = x;`). Using them as a value is an error that points you to `typeid`.

### Type operations

Apart from `typeof`, `decltype` and `discard_const`, which are keywords, these are alias templates in `std::traits` that come with every program. `using std::traits::decay;` brings one in under its short name.

| Operation | Result |
|---|---|
| `typeof(expr)` | The type of a value, without the reference |
| `decltype(expr)` | The declared type of a name, or `T&` for other lvalues |
| `discard_const(T)`, `std::traits::discard_volatile<T>`, `std::traits::discard_cv<T>` | `T` without `const`/`volatile` |
| `std::traits::discard_ref<T>`, `std::traits::discard_pointer<T>`, `std::traits::decay<T>` | `T` without a reference or pointer; `decay` also turns arrays into pointers |
| `std::traits::add_const<T>`, `std::traits::add_volatile<T>`, `std::traits::add_ref<T>`, `std::traits::add_rvalue_ref<T>`, `std::traits::add_pointer<T>` | `T` with that added |
| `std::traits::make_signed<T>`, `std::traits::make_unsigned<T>` | The signed or unsigned version of a number type, floats included |
| `std::traits::promote<T>`, `std::traits::demote<T>` | The next wider or narrower type of the same kind |
| `std::traits::int_from_float<T>`, `std::traits::float_from_int<T>` | The integer or float type of the same width |
| `std::traits::element_type<T>` | The element type of an array, or `char` for strings |
| `std::traits::underlying_type<E>` | The integer type behind an enum |
| `std::traits::return_type<F>` | The return type of a function type |
| `std::traits::common_type<A, B, ...>` | The type all the arguments convert to |
| `std::traits::conditional<condition, A, B>` | `A` when the condition is true, otherwise `B` |

### Traits

Traits are [variable templates](#variable-templates) in the namespace `std::traits`, which comes with every program like the rest of [core](Documentation/Library/core.md#stdtraits). `std::traits::is_integer<T>` is a `constexpr bool`, so it works in `static_assert`, `if constexpr`, `requires` clauses and concepts, and anywhere else a constant does.

| Trait | Result |
|---|---|
| `is_same<A, B>`, `is_convertible<From, To>`, `is_base_of<Base, Derived>` | `bool` |
| `is_const<T>`, `is_volatile<T>`, `is_ref<T>`, `is_lvalue_ref<T>`, `is_rvalue_ref<T>`, `is_pointer<T>`, `is_array<T>`, `is_function<T>`, `is_void<T>` | `bool` |
| `is_integer<T>`, `is_float<T>`, `is_number<T>`, `is_signed<T>`, `is_unsigned<T>`, `is_bool<T>`, `is_char<T>`, `is_string<T>`, `is_enum<T>`, `is_class<T>`, `is_dynamic<T>` and [about 60 more](Documentation/Library/core.md#stdtraits) | `bool` |
| `is_constructible<T, Args...>`, `is_nothrow_constructible<T, Args...>`, `is_constexpr_constructible<T, Args...>`, `is_assignable<T, U>`, `is_nothrow_assignable<T, U>`, `is_constexpr_assignable<T, U>`, `is_destructible<T>`, `is_nothrow_destructible<T>`, and `nothrow`/`constexpr` versions of the default, copy and move ones | `bool`: whether `T(args...)` or `t = u` works, can't throw, or can run while compiling; see [What a type can do](Documentation/Library/core.md#stdtraits) |
| `is_callable<F, Args...>`, `is_function_like<F>`, `can_for_each<T>`, `is_container<T>`, `is_stringifiable<T>`, `has_operator<Op, A, B>`, `overloads_operator<Op, A, B>` | `bool`: whether an `F` can be called with those arguments, whether `T` works in a for-each loop, and whether an operator works on those types; the compiler tries the code quietly to answer. See [Checking what a type can do](Documentation/Library/core.md#checking-what-a-type-can-do) |
| `integer_rank<T>` | An `unsigned int`: the width step of an integer type. The narrowest, `short short int`, is 0, `short int` 1, `int` 2, `long int` 3, and so on up to 8 for `long long integer` |
| `float_rank<T>` | The same for floats: `short short float` is 0, `short float` 1, `float` 2, `double` 4. `int` and `float` share rank 2 |
| `integer_bits<T>`, `float_bits<T>`, `float_mantissa_bits<T>`, `float_exponent_bits<T>`, `array_extent<T>` | `int` sizes |
| `float_digits10<T>`, `float_max_digits10<T>`, `float_exponent_bias<T>`, `float_max_exponent<T>`, `float_min_exponent<T>`, `float_max_exponent10<T>`, `float_min_exponent10<T>`, `integer_digits10<T>` | `int`s describing a number type's precision and exponent range, the same as the members of [float_traits](Documentation/Library/core.md#integer_traits-float_traits-and-numeric_traits) |
| `float_epsilon<T>`, `float_min<T>`, `float_max<T>`, `float_lowest<T>`, `float_subnormal_min<T>` | Values of the float type `T`, worked out while compiling from Fizmo's own float traits (C++'s `std::numeric_limits` for the hardware floats) |

`is_integer` is only for integer types: `bool` and `char` are their own kinds, with `is_bool` and `is_char`. `using std::traits::is_integer;` brings one in under its short name.

Every `bool` trait reads a struct in `std::traits::extend`, which you can specialize with `std::true_type` or `std::false_type` to give your own types an answer; see [Extending a trait](Documentation/Library/core.md#extending-a-trait). `std::traits::integer_traits<T>` and `std::traits::float_traits<T>` give the limits and sizes of the built-in number types, like C++'s `std::numeric_limits`; see [integer_traits and float_traits](Documentation/Library/core.md#integer_traits-float_traits-and-numeric_traits).

```walnut
function main() -> int {
    int: x = 3;
    const int: cx = 4;
    int&: rx = x;
    decltype(rx): alias = x;
    typeof(rx): copy = x;
    std::traits::make_unsigned<int>: u = 7;
    std::traits::conditional<sizeof(int) == 4, int, string>: pick = 9;
    discard_const(typeof(cx)): changeable = 1;
    changeable = 2;
    static_assert(std::traits::is_ref<decltype(rx)>, "decltype keeps the reference");
    static_assert(!std::traits::is_ref<typeof(rx)>, "typeof drops it");
    static_assert(std::traits::is_const<typeof(cx)>, "typeof keeps const");
    static_assert(std::traits::is_same<typeof(x + 2.5f), float>, "int + float is float");
    static_assert(std::traits::is_unsigned<typeof(u)>, "make_unsigned made it unsigned");
    static_assert(std::traits::integer_rank<long int> == 3 && std::traits::float_rank<double> == 4, "ranks");
    static_assert(std::traits::is_nothrow_constructible<int, float> && std::traits::is_constexpr_copy_constructible<string>, "numbers and strings");
    static_assert(std::traits::is_assignable<int, short int> && !std::traits::is_assignable<const int, int>, "a const can't be assigned");
    return 0;
} end function main
```

Most of these can be told about a type of your own; see [Extending traits for your types](#extending-traits-for-your-types).

## Namespaces

```walnut
namespace math {
    function square(int: x) -> int {
        return x * x;
    } end function square

    namespace deep {
        function cube(int: x) -> int {
            return x * x * x;
        } end function cube
    } end namespace deep
} end namespace math

namespace geo::flat {
    function area(int: w, int: h) -> int {
        return w * h;
    } end function area
} end namespace geo::flat

namespace md = math::deep;

function main() -> int {
    int: a = math::square(3);
    int: b = md::cube(2);
    int: c = geo::flat::area(2, 5);
    using namespace math;
    int: d = square(4);
    return 0;
} end function main
```

Here `a` is `9`, `b` is `8`, `c` is `10` and `d` is `16`.

- `namespace a::b { }` declares nested namespaces in one step.
- `namespace short = long::name;` makes an alias.
- `using namespace n;` makes the names in `n` usable without the prefix, until the end of the current block.
- `using a::b;` makes just the one name `b` usable without its prefix, in the current block or namespace. It works for functions (with all their overloads), types, variables, constants and nested namespaces, as in `using geo::Point;` or `using std::io::println;`.

## Files, imports and modules

A program can be several `.wal` files. List them all on the command line, starting with the one that has `main`, or have files import each other.

`#include`, `import` and the command line only take Walnut files: `.wal` and `.walh`. Naming any other kind of file there, such as a Rust or Zig file, is an error. C and C++ files are the one exception, and they go through [extern blocks](#using-c-and-c-files) instead.

### Header files

A `.walh` file is a Walnut header. It holds declarations and their definitions together, like a C++ header that also contains the code, and it is never compiled or linked on its own:
- `#include "shapes.walh"` pastes it into the file, like any `#include`.
- A header is pasted at most once into each file, even if it is included several times, directly or through other headers. No include guards or `#pragma once` are needed.
- Several files of one program can each include the same header. Each gets its own copy, and nothing has to be linked.
- A header can also be imported, like a `.wal` file (`import "shapes.walh" as shapes`).
- Module files found by name are headers (see [Modules by name](#modules-by-name)).
- A header can't be passed to `walnut` on the command line to build a program; include or import it from a `.wal` file. It can be compiled into an object file or a library with `-c`, `--static` or `--shared`, so programs that include it don't compile its code again (see [Libraries and object files](#libraries-and-object-files)).

### Exporting

A file chooses what other files can import:

```walnut
function hello(int: n) -> int {
    return n + 1;
} end function hello

namespace shapes {
    function area(int: w, int: h) -> int {
        return w * h;
    } end function area
} end namespace shapes

export hello
export namespace shapes
```

- `export name` exports a single name.
- `export name as other` exports it under a different name.
- `export namespace n` exports a namespace.
- `export this` exports every global declaration in the file.
- `export { ... }` lists several exports at once.

### Importing

| Form | Gives you |
|---|---|
| `import hello from "lib.wal"` | `hello` |
| `import hello from "lib.wal" as greet` | `hello`, named `greet` |
| `import namespace shapes from "lib.wal"` | `shapes::...` |
| `import "lib.wal" as lib` | Everything `lib.wal` exports, as `lib::...` |
| `import module "greet" from "lib.wal"` | A named module block from that file, as `greet::...` |
| `import module.name` | A module found by name, as `name::...`. A module from Walnut's library is `std::name::...` instead |
| `import module.a.b as x` | The module `a/b`, as `x::...` |
| `import module.io as x` | The library module `io`, as `std::io::...` and `x::...` |

`import { ... }` lists several imports at once.

Paths are relative to the importing file. Importing a name that the other file doesn't export is an error.

### Module blocks

A file can group declarations into a named module, which other files import by name:

```walnut
function hello(int: n) -> int {
    return n + 1;
} end function hello

module greet {
    hello
    function triple(int: n) -> int {
        return n * 3;
    } end function triple
}
```

A module block lists names declared elsewhere in the file, and can also define new functions inside it. A module block isn't exported to plain `import "file" as x` imports; import it with `import module "greet" from "file.wal"`.

### Modules by name

`import module.name` looks for a module file called `name.walh` (or `name.wal`).

**Library modules.** When a module comes from Walnut's own library, it exists in `std::name`: `import module.io` gives `std::io::cout`, and the always-present `core` module gives `std::core::to_string` (plus a few names directly in `std`, such as `std::move`). `import module.io as io` makes `io` another name for `std::io`. The library's modules are listed in [Documentation/Library](Documentation/Library/README.md).

 In `import module.a.b`, the dots become folders, so it looks for `a/b.walh`. The module is reached through its last name part (`b::`), or through the name given with `as`. A module whose name is a keyword, such as `module.string`, must be imported with `as`.

Walnut searches these folders in order:
1. every `-M <dir>` given on the command line
2. the folders listed in the `WALNUT_MODULE_PATH` environment variable (separated by `:`, or `;` on Windows)
3. the `runtime` folder that comes with Walnut
4. Walnut's own library, which is built into the `walnut` program

A module file usually `#include`s its implementation files and lists its exports:

```
#include "greet_impl/hello.walh"
#include "greet_impl/shout.walh"
export hello
export shout
```

### Linking between files

`extern` declares a function or variable that is defined in another `.wal` file of the same program. That file can be listed on the command line or imported. Its signature must match the definition exactly.

```
extern function helper(int: x) -> int;
extern int: shared_counter;
```

Several declarations can share one `extern` by putting them in an extern block, which closes with `end extern`:

```
extern {
    function helper(int: x) -> int;
    int: shared_counter;
} end extern
```

`extern` also reaches `local` declarations in other files, but not `hidden` ones.

When the defining file isn't being compiled, the definition can come from an object file or library instead: `walnut run main.wal util.o` links `util.o`, made earlier with `walnut build -c util.wal`. An `extern` with no definition among the Walnut files is allowed when the program links object files or libraries, and the linker reports it if none of them has it.

### Libraries and object files

`walnut build` makes a program by default. Three options make something to link instead:

| Option | Makes | Default name |
|---|---|---|
| `-c` | One object file | `util.o` for `util.wal` |
| `--static` (or `--lib`) | A static library | `libshapes.a` for `shapes.walh` |
| `--shared` | A shared library | `libshapes.so` on Linux, `libshapes.dylib` on macOS, `shapes.dll` and its import library `libshapes.dll.a` on Windows |

```
walnut build --static shapes.walh
walnut build --shared shapes.walh -o out/libshapes.so
walnut build -c util.wal
```

- The inputs can be `.wal` and `.walh` files, and C and C++ files as for a program. Their compiled code goes into the output; C and C++ libraries given with `-l` or on the command line are remembered, and linked into programs that use the library.
- A library can't have `main` or top-level statements. An object file made with `-c` can, and is then the program's entry point when it's linked.
- The standard library modules aren't put into a static library or an object file; each program links its own (see [The precompiled standard library](#the-precompiled-standard-library)). A shared library holds the modules it uses, since it has to work on its own.

**The `.walnut` file.** Each output gets a small text file next to it with the same name and `.walnut` instead of its extension (`libshapes.walnut`, `util.walnut`). It records which Walnut files were compiled in (by a hash of their contents), which `walnut` built them and with which safety options and `-D` macros, which standard library modules they use, what else has to be linked, and the [`expects`](#checking-arguments-with-expects) checks of functions whose code isn't in the headers. Keep it next to the library.

**Using a library.** A program uses the compiled code instead of compiling the library's Walnut code again in two ways:
- Link it: `walnut run main.wal shapes/libshapes.a`, or `-L shapes -l shapes`.
- Include or import a header that sits in the same folder as the library and its `.walnut` file. Walnut finds the library and links it, so nothing has to be named on the command line:

```
shapes/
    shapes.walh
    libshapes.a
    libshapes.walnut
```

```walnut
#include "shapes/shapes.walh"

function main() -> int {
    return shapes::seven() - 7;
} end function main
```

For every included or imported file, Walnut compares the file with the hashes in the `.walnut` file. When it matches, the program only declares that file's functions, classes and globals, and their code comes from the library. When it doesn't match, because the header was edited after the library was built, the file is compiled from source as usual. Files named on the command line are always compiled from source.

- Templates, `inline` functions, and functions with function parameters are compiled into each program that uses them, so a library can use its templates with the program's own types. When a template is used with the same arguments in a library and in the program, the linker keeps one copy.
- A library's global variables are set up before `main` runs, in the order their files were included, the same way as when they're compiled from source.
- A header's global variables exist once in a library or object file and in every program that uses it, however many files include the header. (A program compiled from source gives each file that includes the header its own copy, as described in [Header files](#header-files).)
- A library only fits programs built by the same version of `walnut`, for the same kind of computer, with the same [safety checks](#safety-checks) and `-D` macros (both change the code that's generated). For a library that doesn't fit, `walnut` prints a warning and compiles its Walnut code from source instead, which works when its headers hold the code. A library built from `.wal` files whose code isn't in its headers has to be built again.
- `walnut build a.o b.o -o program` links object files and libraries without any `.wal` file; one of them has to hold `main`.

**Shared libraries at run time.** A program linked with a shared library needs to find it when it starts:
- On Linux and macOS, `walnut` records the library's folder and the program's own folder in the program (its rpath), so it runs from where it was built, and also when the library is copied next to it.
- On Windows a DLL has to be next to the `.exe` or on `PATH`. `walnut build` copies the DLLs the program uses next to it, and `walnut run` adds their folders to `PATH`.
- `--lib-dir <folder>` keeps them out of the program's folder: `walnut build` copies the shared libraries into that folder next to the program, and makes the program look there. On Linux and macOS this is an rpath of `$ORIGIN/<folder>` (`@executable_path/<folder>` on macOS). On Windows the folder becomes a private assembly: it gets a `<folder>.manifest` listing the DLLs, and the program gets a manifest that names the folder, which Windows reads before it loads the DLLs. This needs `windres` (or `llvm-windres`) next to the C++ compiler, which `walnut init`'s compiler has. The folder name can only use letters, digits, `.`, `_` and `-`.

```
walnut build game.wal -o dist/game --lib-dir libs
```

```
dist/
    game.exe
    libs/
        libs.manifest
        physics.dll
```

- fizmo is linked statically, and on Windows the compiler from `walnut init` links the C++ runtime statically too, so the only DLLs a Walnut program needs there are the ones you link yourself.

### Building for Android

`walnut` on Linux, macOS or Windows can build Walnut code for Android with the [Android NDK](https://developer.android.com/ndk) and Walnut's Android kit (`Walnut-<version>-android-kit.zip` on the Releases page, which holds fizmo built for each Android ABI). An Android app loads its code from a shared library, so this is usually a `--shared` build:

```
walnut build --shared game.wal --android arm64-v8a --android-kit ~/Walnut-android-kit --ndk ~/Android/Sdk/ndk/27.2.12479018
```

This makes `libgame.so` for the app's `lib/arm64-v8a` folder. Without `--shared` it makes an Android program, which runs from `adb shell`.

| Option | Meaning |
|---|---|
| `--android <abi>` | The Android ABI to build for: `arm64-v8a` (`arm64`), `x86_64`, `armeabi-v7a` (`arm`) or `x86`; the kit has to have that ABI (the released kit has `arm64-v8a` and `x86_64`) |
| `--android-kit <dir>` | The kit's folder; also `WALNUT_ANDROID_KIT`, or a folder named `android-kit` in the Walnut folder, next to `bin` |
| `--ndk <dir>` | The NDK; also `ANDROID_NDK_HOME` or `ANDROID_NDK_ROOT`. `--cxx` picks a compiler yourself instead |
| `--android-api <n>` | The oldest Android version the code runs on, as an API level (the default is the kit's, 24, which is Android 7.0) |

- The C++ runtime is linked into the library (`-static-libstdc++`), so the app doesn't need `libc++_shared.so`, and the library is aligned for 16 KB memory pages, which Google Play requires.
- `walnut run` can't run Android code on the computer; copy the program or library to the device.
- The build cache keeps Android builds separate from the computer's own, since the compiler is different.

To run Walnut on an Android device itself instead, use the Termux download (see [the README](README.md#installing)).

### The precompiled standard library

With `build` and `run`, the standard library modules a program uses are compiled once and kept in the [build cache](#the-command-line), one module at a time, for each C++ compiler and set of options. Later programs that use the same modules only compile their own code, so building a new program, or one whose classes or signatures changed, is several times faster. The first program to use a module pays for compiling it.

- `walnut library --precompile` compiles all of them ahead of time, for example right after installing `walnut`, so even the first program doesn't wait for them. It takes the options that change the compiled code, such as `--cxx`, `-O3`, `-g` or `--check-bounds`, and precompiles the modules for that combination.
- `walnut init` runs `walnut library --precompile` for you once it has set up or found a compiler, unless you give it `--no-precompile`.
- A Walnut package can ship the modules already compiled, in a `std-prebuilt` folder next to `bin`; the Windows `-with-compiler` downloads do. Walnut uses a shipped module when it was compiled by the same Walnut, with a compiler of the same version and the same options, wherever the package was extracted, and compiles it into the cache otherwise. `walnut library --precompile --into <folder>` writes such a folder, for whoever makes the package.
- `--no-prebuilt-std` compiles the modules with the program instead, as before.
- `--keep-cpp`, `--debug-cpp`, `--line-map` and `--no-cache` always compile them with the program, so the generated C++ is complete.

## Calling C and C++

Walnut programs reach the rest of the system (the screen, files, the network) through C and C++ code.

```walnut
extern "C" function puts(string: line) -> int;
extern "C" function abs(int: x) -> int;

function main() -> int {
    puts("from C");
    return abs(-3) - 3;
} end function main
```

**Declaring native functions**
- Declare a C function with `extern "C"`, or a C++ function with `extern "C++"`.
- Several functions can share one `extern "C"` or `extern "C++"` in an extern block. It can only hold function declarations (and, for `extern "C++"`, [C++ classes](#using-c-classes)), can only appear at file or namespace level, and closes with `end extern`:

```walnut
extern "C" {
    function abs(int: x) -> int;
    function labs(long int: x) -> long int;
} end extern

function main() -> int {
    return abs(-3) - 3;
} end function main
```

- An `extern "C++"` function declared inside `namespace mylib` refers to the C++ function `mylib::name`.
- Declare it `noexcept` when it can't throw. Otherwise Walnut assumes it can, and it can't be called from a `noexcept` function or a destructor.

**Types that can cross**
- integers up to 64 bits (`long int` is C's `long`)
- `short float` and `short short float`, converted to and from C's `double` and `float`
- `bool`, `char`, `string` (C's `const char*`, or C++'s `std::string`) and `const string&`
- `void`, as a return type
- for `extern "C++"` only: integers wider than 64 bits and floats other than `short float` and `short short float` (64 and 32 bits). They arrive in C++ as Walnut's runtime types, such as `walnut_rt::i2048` for `long long integer` or `walnut_rt::f2048` for `long long double`, declared in `walnut_runtime.hpp`

### Using C and C++ files

`from` after the language names the files that hold the code, so nothing has to be passed on the command line:

```
extern "C" from "vec.h", "vec.c" {
    function vec_dot(long int: ax, long int: ay, long int: bx, long int: by) -> long int;
} end extern

namespace words {
    extern "C++" from "shout.hpp" {
        function shout(const string&: s) -> string;
    } end extern
} end namespace words
```

- Paths are relative to the folder of the file that names them. A file that doesn't exist is an error.
- **Source files** (`.c`, `.cpp`, `.cc`, `.cxx`) are compiled and linked into the program. `.c` files are compiled as C.
- **Object files and libraries** (`.o`, `.obj`, `.a`, `.so`, `.dylib`, `.lib`, `.dll`) are linked in.
- **Headers** (`.h`, `.hpp`, `.hh`, `.hxx`) are included in the generated C++, so header-only code works: inline functions, and templates called with the types you declare. The functions are then called with the header's own declarations, so the Walnut declaration only has to be callable the same way; it doesn't have to repeat the C++ signature exactly. A `.h` named in an `extern "C"` block is included as C.
- A header only declares functions, so if the code lives in a separate source file, name both, as with `vec.h` and `vec.c` above.
- Each file is compiled or included once, however many declarations name it.
- A header in angle brackets, such as `from "<vector>"`, is a system or library header: it is included as `#include <vector>` and found on the C++ compiler's include path instead of next to the Walnut file.
- `from` also works on a single declaration: `extern "C" from "vec.c" function vec_dot(...) -> long int;`.
- With a block, each function you use needs a Walnut declaration. To have Walnut read them from the header instead, see the next section.

### Reading C and C++ headers

Ending an `extern ... from` with `;` instead of a block makes Walnut read the headers and declare every function in them that Walnut can call:

```
extern "C" from "vec.h", "vec.c";
extern "C++" from "shapes.hpp", "shapes.cpp";

function main() -> int {
    return static_cast<int>(vec_dot(1, 2, 3, 4)) + geo::width_of(5);
} end function main
```

- Only functions declared in the named headers themselves are taken, not ones from headers they include. Source files in the list are compiled and linked as usual.
- C++ namespaces become Walnut namespaces: `geo::width_of` above is the C++ function `geo::width_of`. Read C++ headers at file level, not inside a Walnut namespace.
- C functions are declared `noexcept`. C++ functions are `noexcept` when the header says so.
- Parameter and return types are matched to Walnut types by their size: `int` is `int`, `long` is `long int` on Linux and `int` on Windows, `unsigned char` is `unsigned short short int`, `float` is `short short float` and `double` is `short float`. A C `const char*` is a `string`, and in C++ `std::string` and `const std::string&` are `string` and `const string&`.
- Functions Walnut can't use are left out: ones that take `...`, templates, operators, and ones whose types can't cross (pointers, structs, references to other types). Using one gives an error that says why, such as "'ml_sum' is declared in mathlib.h, but Walnut can't use it: it takes a variable number of arguments ('...')".
- A template can still be used by declaring the versions you need in an `extern "C++" from "file.hpp" { ... } end extern` block.
- Headers are read with libclang, which Walnut looks for on the system (for example after `sudo apt install libclang-dev`). The `WALNUT_LIBCLANG` environment variable can point at it directly.
- Walnut reads the headers with the same include folders and settings as the C++ compiler it uses, plus the `-I` folders.

### Using C++ classes

An `extern "C++"` block can also declare a C++ class, so Walnut code can create its objects and call their methods. The class's fields stay in C++; the Walnut declaration lists the constructors, methods and operators Walnut may use. Given this header:

```cpp
#pragma once
#include <string>

namespace geo {
    class Counter {
    public:
        Counter() = default;
        explicit Counter(long start) : m_count(start) {}
        void add(long amount) { m_count += amount; }
        long count() const { return m_count; }
        static Counter starting_at(long start) { return Counter(start); }
        bool operator<(const Counter& other) const { return m_count < other.m_count; }
        std::string label() const { return "count " + std::to_string(m_count); }
    private:
        long m_count = 0;
    };

    inline long doubled(const Counter& c) { return c.count() * 2; }
}
```

the class is used from Walnut like this:

```walnut
namespace geo {
    extern "C++" from "geo/counter.hpp" {
        class Counter {
        public:
            constructor();
            constructor(long int: start);
            function add(long int: amount) -> void;
            function count() const -> long int;
            static function starting_at(long int: start) -> Counter;
            operator(<) function(const Counter&: other) const -> bool;
            function label() const -> string;
            function doubled() const -> long int as "geo::doubled";
            function add_twice(long int: amount) -> void {
                add(amount);
                add(amount);
            } end function add_twice
        } end class Counter
    } end extern
} end namespace geo

function main() -> int {
    geo::Counter: a;
    a.add(5);
    geo::Counter: b = geo::Counter::starting_at(10);
    b.add_twice(1);
    bool: smaller = a < b;
    string: shown = b.label();
    long int: twice = a.doubled();
    return 0;
} end function main
```

Here `a.count()` is `5`, `b.count()` is `12`, `smaller` is `true`, `shown` is `"count 12"` and `twice` is `10`.

**Declaring the class**
- The C++ name comes from the Walnut namespaces around the block, as for functions: `geo::Counter` above. `as` gives a different name: `class List as "std::vector"`.
- A method or constructor without a body ends with `;` and calls the C++ method of the same name. `as "name"` calls a C++ method with another name (`as "data"`, or `as "operator[]"`), and `as "ns::function"` (a name with `::`) calls a free C++ function with the object as its first argument, like `geo::doubled` above. An operator without `as` uses the same C++ operator.
- A constructor's arguments go to the C++ constructor. A constructor with `as "ns::make"` initializes the object with what that C++ function returns.
- In a class template, an `as` name can use the template's parameters, which are replaced by the class's arguments: in `List<T>`, `constructor(T...: items) as "ns::make_list<T>";` calls `ns::make_list<std::string>` for a `List<string>`.
- A method can also have a Walnut body, like `add_twice` above, to add methods the C++ class doesn't have or to check arguments first. A Walnut body can call the other methods, but can't reach the C++ fields.
- A class with no constructors can be created without arguments. A C++ class can't declare fields, a destructor (the C++ destructor runs on its own), virtual methods or base classes.
- Only the methods a program calls are generated, so a template can declare methods that only compile for some types, the same as in C++.
- A method can be a template of its own. With a Walnut body it needs no `as`; without a body it must have one, and the call goes to that C++ name with the arguments forwarded as they came, so a pack keeps its references and moves: `template <typename... Ts> function emplace_back(Ts&&...: args) -> T& as "ns::emplace_back";` calls `ns::emplace_back(object, std::forward<Ts>(args)...)`. Each set of argument types the program uses becomes one C++ method.

**Templates.** A class template becomes a C++ class template with the same arguments: `List<string>` below is `std::vector<std::string>`, and an `int` template parameter passes an integer, as in `SmallVector<T, 8>`.

```walnut
import module.io

extern "C++" from "<vector>" {
    template <typename T>
    class List as "std::vector" {
    public:
        constructor();
        constructor(long int: count, const T&: value);
        function size() const -> long int;
        function push_back(const T&: value) -> void;
        function data() -> T*;
        function begin() -> T* as "data";

        function end() -> T* {
            return data() + size();
        } end function end

        operator([]) function(long int: index) -> T& {
            if (index < 0 || index >= size()) then {
                throw "index out of range";
            }
            return data()[index];
        }
    } end class List
} end extern

function main() -> int {
    List<string>: names(2, "?");
    names.push_back("ann");
    names[0] = "bob";
    for (const string&: n in names) {
        std::io::print(n, " ");
    }
    std::io::println();
    return 0;
} end function main
```

This prints `bob ? ann`.

**Values crossing.** Integers, floats, `bool` and `char` are converted to and from the C++ types of the same size, as for functions. A parameter or result whose type is a template parameter (`const T&`, `T&`) is passed as Walnut's own type, so `List<int>` holds Walnut `int`s. A Walnut object of a C++ class passes as the C++ object. A method that returns a pointer can also return a C++ iterator into a container whose elements are stored in one block (`std::vector`, `std::string`), as `begin` does above.

**Using the objects**
- Objects of C++ classes copy and move with the C++ class's own copy and move.
- `for (x in c)` works when the class has `begin()` and `end()` that return pointers.
- `==` and other operators work only when they are declared in the block; Walnut doesn't generate them for C++ classes.
- `sizeof` gives the C++ size.
- C++ code can't call Walnut operators: a C++ algorithm that compares elements with `<` or `==` works on numbers and strings, but not on Walnut classes. Write that method in Walnut instead, as the [collections](Documentation/Library/collections.md) module does for `sort` and `find`.

### Writing C and C++ code in Walnut files

`extern "C" code { ... } end extern` and `extern "C++" code { ... } end extern` hold C or C++ code written directly in a `.wal` or `.walh` file. Walnut doesn't read the code itself: it compiles each block as its own C or C++ file and links it into the program. To call the functions from Walnut, declare them in an extern block, as for any C or C++ function:

```
extern "C++" code {
    #include <string>

    std::string reverse_text(const std::string& s) {
        return std::string(s.rbegin(), s.rend());
    }
} end extern

extern "C++" {
    function reverse_text(const string&: s) -> string;
} end extern
```

- A block can only be at file or namespace level. The code inside is compiled as written, so a namespace around the block doesn't put the C++ code in that namespace.
- Errors in the code are reported at the right line of the `.wal` file.
- `#include "..."` inside the block searches the folder of the `.wal` file that contains it.
- Each block is compiled once, even when a header with a block is included in several files.
- Because each block is compiled as its own file, Walnut can only call functions the block really defines: not `inline` functions, and not templates.
- The block ends at the `}` that matches its `{`. Braces inside strings, character literals and comments don't count.

**Providing the code on the command line.** Instead of `from`, the C or C++ files can be passed on the command line, or a library linked with `-L <dir> -l <name>`:

```
walnut run main.wal native.c
walnut run main.wal -L ./lib -l mylib
```

A Walnut module can wrap native functions behind a Walnut interface, so other files just `import` it.

## The preprocessor

The preprocessor runs before everything else, as in C.

| Directive | Does |
|---|---|
| `#include "file"` | Inserts a `.wal` or `.walh` file. Searches the current file's folder, then `-I` folders, then the working folder |
| `#include <file>` | Searches `-I` folders, then the working folder |
| `#pragma once` | Includes this file only once |
| `#define NAME value` | A macro |
| `#define F(a, b) body` | A macro with parameters; `...` with `__VA_ARGS__` takes extra arguments |
| `#undef NAME` | Removes a macro |
| `#if`, `#elif`, `#else`, `#endif` | Conditional code |
| `#ifdef NAME`, `#ifndef NAME` | Code kept only if `NAME` is or isn't defined |
| `#error "msg"`, `#warning "msg"` | Reports an error or a warning |

**`#if` conditions**
- `defined(NAME)` tests whether a macro exists.
- Integer arithmetic and comparison operators work.
- `true` and `false` are allowed.
- A name that isn't defined counts as 0.

**Inside a macro body**
- `#x` turns a parameter into a string.
- `a ## b` glues two tokens together.

**Built-in macros**
- Position: `__LINE__`, `__FILE__`, `__FILE_PATH__`, `__FILE_RELATIVE_PATH__`.
- Operating system: `__OS__` (for example `"Linux"`), and `__IS_OS_LINUX__`, `__IS_OS_WINDOWS__`, `__IS_OS_MACOS__` and so on, which are `true` or `false`.
- Architecture: `__ARCH__` (for example `"x86_64"`) and `__IS_ARCH_X86_64__` and so on.
- SIMD support: `__IS_SIMD_...__`.

`-D NAME=value` on the command line defines a macro; a bare `-D NAME` defines it as 1.

```walnut
#define SQUARE(x) ((x) * (x))
#define STR(x) #x
#define JOIN(a, b) a ## b

function main() -> int {
    int: JOIN(my, value) = SQUARE(4);
    string: spelled = STR(a + b);
#ifdef DEBUG
    string: build = "debug";
#else
    string: build = "release";
#endif
    return 0;
} end function main
```

Here `myvalue` is `16`, `spelled` is `"a + b"`, and `build` is `"release"` (or `"debug"` with `-D DEBUG`).

## Safe code

`safe` marks code that follows stricter rules, in the spirit of Rust: no raw pointer tricks, memory from `new` and moved values tracked while compiling, objects named explicitly, integer overflow caught, and the [ownership checks](#safety-checks) always on. Code that isn't marked works exactly as before, so a program can be made safe one function or class at a time.

```walnut
import module.io
import module.memory

safe class Account {
    long int: balance = 0;
public:
    function deposit(self&, long int: amount) -> void {
        self.balance += amount;
    } end function deposit

    function total(const self&) -> long int {
        return self.balance;
    } end function total
} end class Account

safe function main() -> int {
    Account: a;
    a.deposit(40);
    auto: shared = std::memory::make_shared<Account>();
    shared->deposit(2);
    std::io::println(a.total() + shared->total());
    return 0;
} end function main
```

This prints `42`.

**Marking code safe**

| Written | What is safe |
|---|---|
| `safe function f() -> int { ... }` | One function |
| `safe class Name { ... }`, `safe struct`, `safe union` | Every method, constructor and destructor of the class, including ones defined outside it |
| `safe namespace name { ... } end namespace name` | Everything in the namespace |
| `safe { ... } end safe` | Every declaration inside, at file or namespace level; use it to make a whole file safe |
| `safe { ... }` inside a function | The statements in the block |
| `safe(compile)` in place of `safe`, in any of the forms above | The same code, checked by every rule that works while compiling, but without the runtime overflow check (see below) |

`safe` is only special in these places, so it can still be used as a name elsewhere. Lambdas and nested functions follow the code around them.

Code that isn't marked `safe` can already do anything. When safe code needs something the rules don't allow, mark just that part `unsafe`:

| Written | What it does |
|---|---|
| `unsafe function f() -> int { ... }` | One function inside a safe region isn't checked |
| `unsafe function`, `unsafe operator(...)`, `unsafe constructor`, `unsafe destructor`, `unsafe template <...>` in a class | One member of a safe class isn't checked, including when its body is written outside the class |
| `unsafe { ... }` inside a function | The statements in the block aren't checked |
| `unsafe { ... } end unsafe` | Every declaration inside isn't checked, at file or namespace level |

Everything else in the region is still checked, so the code you have to trust stays small and easy to find. `unsafe` has no effect outside safe code, since nothing there is checked anyway; the compiler warns about it there and carries on. A `safe` block inside `unsafe` code is checked again. Like `safe`, `unsafe` is only special in these places, so it can still be used as a name.

```walnut
import module.io

safe class Buffer {
    int*: items = nullptr;
    int: count = 0;

public:
    constructor(int: n) : items = new int[n], count = n { }

    destructor() {
        delete[] self.items;
    }

    unsafe function at(const self&, int: i) -> int& {
        return self.items[i];
    } end function at

    function first(const self&) -> int {
        return self.at(0);
    } end function first
} end class Buffer

function main() -> int {
    Buffer: b(3);
    b.at(0) = 4;
    std::io::println(b.first());
    return 0;
} end function main
```

This prints `4`. Indexing `self.items` is only allowed because `at` is `unsafe`; everything else in `Buffer`, including the `new[]` and `delete[]`, is still checked.

**Functions that hand over memory: `owned`.** A pointer returned from a call normally can't be deleted in safe code, because the compiler can't tell whether it's the caller's to free. Writing `owned` before the pointer type says it is:

```walnut
safe function make_ints(int: n) -> owned[] int* {
    return new int[n];
} end function make_ints

safe function main() -> int {
    int*: p = make_ints(3);
    delete[] p;
    return 0;
} end function main
```

- `-> owned T*` hands over memory from `new`, and `-> owned[] T*` memory from `new[]`.
- In safe code, the result of an `owned` call counts as memory from `new` made right there: it has to be deleted (with the matching `delete` or `delete[]`), returned, moved, or stored, exactly once, and throwing the result away is an error.
- A safe `owned` function is checked too: every `return` has to give memory from `new` (or `new[]`), a local pointer that holds it, the result of another `owned` call of the same kind, or `nullptr`. A function that hands over memory some other way, such as from a field, is marked `unsafe`, and `owned` is then a promise the compiler trusts.
- `owned` only changes what the compiler checks; the function and its result are the same as without it. C++ bindings can use it too, as in `function release() -> owned[] T*;`.

In the standard library, `release()` on `DynamicArray`, `SmallVector`, `UniquePtr` and `UniqueArray` returns `owned` memory, so safe code can take it and free it.

**The rules.** Breaking one is a compile error that says what to do instead.

- **Methods name their object.** Every method that isn't `static` takes a [receiver](#receivers), conversion operators included (`operator(bool) function(const self&)`), and fields and methods are reached through `self` or `this->`, in constructors too. In a class template this is checked where the template is written, so a method that is missing its receiver is reported even if no program uses it yet.
- **Raw pointers only where the compiler can follow them.** `*p` and `p->x` work when `p` is a local pointer variable that holds memory from `new` made in the same function and not deleted yet, or the address of a local variable that still exists. On any other pointer (a parameter, a global, a field, the result of a call) they are errors (except inside `unsafe` code), and so are `p[i]`, pointer arithmetic, and `++`/`--` on a pointer. `this->x` and `self` are fine, and so are references, `std::memory::UniquePtr` and `SharedPtr` (`make_unique`, `make_shared`), `std::optional::Optional`, and the containers in `std::collections`. Taking an address with `&x` is allowed, and the pointer can be passed on.
- **`new` and `delete` are tracked.** Memory from `new` has to end up in exactly one place on every path through the function: deleted once, returned, moved away with `std::move`, or stored in a field or container (`self.p = q;`, `list.push_back(q)`). Passing the pointer to a function only lends it, so the memory still has to be deleted afterwards. These are errors:
  - memory from `new` that is never deleted, or deleted on only some paths (`if (c) then { delete p; }`)
  - deleting twice, including through a copy (`int*: q = p; delete q; delete p;`), and deleting on some paths before deleting again
  - using a pointer after its memory was deleted, even just to read or pass the pointer, until it's given a new value
  - `delete` on memory made with `new[]`, or `delete[]` on memory made with `new`
  - `delete` on a pointer the compiler didn't see come from `new` (a parameter, the result of a call that isn't [`owned`](#safe-code), `&x`); deleting a pointer that is `nullptr` on some paths is fine
  - `new` outside a function, such as a global `int*: p = new int(1);` (a field's default value is fine)

  Fields can be deleted too, as in a destructor's `delete this->p;`. Within one function, deleting the same field twice, or using it after deleting it, is an error until it's given a new value (`self.p = nullptr;`).
- **Moves are tracked.** After `std::move(data)`, using `data` or moving it again is an error until it's given a new value. This covers fields (`std::move(self.items)`), moving inside a loop (the second time through moves it again), moving on only some paths (`if (c) then { take(std::move(data)); } take(data);`), and using a whole object after one of its fields was moved out.
- **No escape hatches.** `reinterpret_cast`, `const_cast`, reading or writing a field of a `union`, `goto`, and `extern "C"` or `extern "C++"` code blocks are errors.
- **Integer overflow stops the program.** `+`, `-`, `*`, negation, `++`, `--` and the compound assignments (`+=` and so on) on integers are checked while the program runs, and a result that doesn't fit stops it with `walnut runtime error: integer overflow in safe code: ...` and exit code 70. Outside safe code they become `inf` (or 0 for an unsigned result below zero), unless the program is built with `--check-overflow`.
- **Ownership is checked.** The compile-time checks of [`--ownership`](#safety-checks) (use after move, use after `delete`, references and pointers to locals that are gone) run on all safe code without the flag, and what would be warnings there are errors.
- **`switch` is exhaustive.** A case can't fall through to the next one unless it ends with `fallthrough;`, and a `switch` on an enum must handle every value or have a `default:`.

```walnut
function read_second(int*: p) -> int {
    return *(p + 1);
} end function read_second

safe function second(int: a, int: b) -> int {
    array[2] int: both = {a, b};
    return read_second(&both[0]);
} end function second

function main() -> int {
    int: got = second(4, 9);
    return 0;
} end function main
```

Here `got` is `9`. Writing `*(&both[0] + 1)` inside `second` would be two errors, one for the arithmetic and one for reading through the pointer; `read_second` isn't marked `safe`, so it may do both.

**Only the compile-time rules: `safe(compile)`.** Integer overflow is the one rule that costs something while the program runs. `safe(compile)` follows every other rule, with the same errors, but its integers overflow the way they do in ordinary code: to `inf`, or to 0 for an unsigned result below zero (and with `--check-overflow` they stop the program, as everywhere else). It's for code that should be checked as carefully as `safe` code but must keep its ordinary behavior and speed, which is how the standard library uses it.

```walnut
import module.io

safe(compile) function doubled(int: a) -> int {
    return a * 2;
} end function doubled

function main() -> int {
    safe(compile) {
        int: big = 2147483647;
        std::io::println(doubled(big) * 2147483647 * 4);
    }
    return 0;
} end function main
```

This prints `∞`; with `safe` in place of `safe(compile)` the program would stop with an overflow error instead. A `safe` or `safe(compile)` mark on a function or class inside a `safe(compile)` region keeps its own meaning, so `safe function` inside one still checks overflow.

```walnut
import module.io as io

function show(string: s) -> void {
    io::println(s);
} end function show

function main() -> int {
    safe {
        string: data = "hello";
        show(std::move(data));
        show(std::move(data));

        int*: p = new int(5);
        io::println(*p);
        delete p;
        delete p;

        int*: kept = new int(7);
        show("kept is never deleted");
    }
    return 0;
} end function main
```

`walnut check` reports:

```
[Semantic] tracked.wal:11: 'data' is moved again, but it was already moved on line 10; give it a new value before moving it again
[Semantic] tracked.wal:16: 'p' is deleted twice (it was already deleted on line 15)
[Semantic] tracked.wal:18: 'kept' holds memory from 'new' that is never deleted before its block ends (this is an error in safe code)
```

- A `safe { }` block inside an ordinary function follows all the rules, including the tracking of `new`, `delete` and moves. The compiler follows the whole function, so it reports a problem when either part of it is in the block: memory from `new` made in the block that is never deleted, a value moved or deleted in the block and used later, or a use in the block of something moved or deleted before it.
- The `--safe` command-line option is a different thing: it turns on the runtime checks for the whole program (see [Safety checks](#safety-checks)). The two work well together.
- Safe code can use any module. Calling a library function from safe code is always allowed, whether or not the function itself is safe.

**The standard library is safe code.** Every module of the standard library is written inside `safe(compile)` regions, so it follows the same rules as your safe code (methods with receivers, `self.` for members, no raw pointer tricks outside the parts listed below, tracked `new` and `delete`) while its runtime behavior is exactly that of ordinary code: overflow still becomes `inf`, and nothing is checked while the program runs that wasn't before.

The parts that can't be safe, because they are built directly on raw pointers, are left outside the regions, the way your own code would put them in a function that isn't marked `safe`. All of them can still be called from safe code:

| Module | Left outside the safe regions |
|---|---|
| `algorithms` | The algorithms that step through an iterator range themselves with `++`, `[]` or pointer arithmetic (`find`, `copy`, `fill`, `transform`, `merge`, the heap functions, the searches and so on), since the iterators are usually raw pointers. The ones that only call other algorithms, and the versions that take a whole container, are safe |
| `collections` | `Span`, `LinkedList`, `Deque`, `UnorderedMap`, `Map`, `Set`, `OrderedMap`, `DefaultMap`, `Cache`, `Trie`, `TrieMap` and `WhereQuery`, which keep raw pointers to their storage or hand them out (`find` returns a pointer), and the tree and hashing helpers under them. `Vector`, `DynamicArray` and `SmallVector` are in safe regions, with only the methods that index or step through their storage pointer marked `unsafe` (element access, the sorts and searches, and the methods that loop over `data()`). `Stack`, `Queue`, `PriorityQueue`, `UnorderedSet`, `OrderedSet`, `Counter` and the rest are safe |
| `io` | `ios_base`, `ios`, `ostream`, `istream`, `iostream`, `spanbuf` and `syncbuf`, which hold a pointer to their buffer |
| `iterators` | The pointer, index, linked-node, tree and sparse-slot iterators, and the buffer `zip` uses |
| `linalg` | One helper that gives the end pointer of a fixed-size vector |
| `memory` | `UniquePtr`, `UniqueArray`, `SharedPtr`, `SharedArray`, `WeakPtr`, `EnableSharedFromThis` and their reference counting. `make_unique_array`, `make_shared_array`, `unique_array_from` and `shared_array_from` are safe |
| `optional` | The `?.` and `?` helpers for raw pointers and pointer-like objects |
| `threading` | The spin lock guard |

`walnut library --verify` checks all of this: it runs the safe-code rules over every module, including the methods no program calls, checks that every method of every class template has its receiver, and reports any problem. A template's code is checked in full once it's used with real types, so `walnut library --verify programs.wal` also checks the templates the way those programs use them, such as a sort over raw pointers or a collection of a particular type. In a normal build, problems inside the library are never reported, so a library template used with an unusual type can't stop your program from compiling.

## The command line

```
walnut <command> [options] <main.wal> [more.wal ...] [C/C++ files] [-- program arguments]
```

The files can be `.wal` files, C and C++ source files (`.c`, `.cpp`, `.cc`, `.cxx`), object files (`.o`, `.obj`) and libraries (`.a`, `.so`, `.dylib`, `.lib`, `.dll`). Anything else is an error, including C or C++ headers, which are included instead, and `.walh` headers, except when they're built into a library with `-c`, `--static` or `--shared`.

| Command | Does |
|---|---|
| `check` | Reports errors and warnings without building |
| `emit` | Prints the generated C++ (or writes it with `-o`); with `-E`, `-S`, `--llvm-ir` or `--preprocessed-cpp`, the preprocessed Walnut source, the assembly, the LLVM IR or the preprocessed C++ instead (see [Looking at the generated code](#looking-at-the-generated-code)) |
| `build` | Builds an executable without running it; with `-c`, `--static` or `--shared`, an object file or a library (see [Libraries and object files](#libraries-and-object-files)) |
| `run` | Builds the program and runs it |
| `profile` | Builds the program with timing added, runs it, and reports its slowest lines, functions and files and which classes could be smaller, with suggestions for speeding them up; `--memory` adds what allocates the most and `--complexity` measures how each function grows (see [Profiling](#profiling)) |
| `complexity` | Estimates how each function's time and memory grow with the size of its input, like `O(n)` or `O(n^2)`; with `--run` it also runs the program and measures them (see [Complexity estimates](#complexity-estimates)) |
| `clean` | Deletes the build cache |
| `highlight` | Prints what each name and operator in the file is, and its errors and warnings, as JSON for editors. With `--stdin`, the file's text comes from standard input. It also takes a `.walh` file. The format is in [the VS Code extension's README](Tools/vscode-walnut/README.md#the-highlight-command) |
| `complete` | With `--at LINE:COL` (from 1, the column in bytes), prints what can be typed at that spot as JSON, for editors' autocomplete. After `.` or `->` it lists the members of the value's type, after `::` what's inside the namespace, class or enum, and otherwise every name in scope there (locals declared further down are left out). It works on unfinished code, so the line being typed doesn't have to compile. The answer is `{"start": column, "mode": "member" \| "scope" \| "name" \| "none", "items": [{"label", "kind", "detail"}]}`, where `start` is the byte column (from 0) where the word being completed starts and `detail` is a type or signature. Also takes `--stdin` and `.walh` files |
| `library` | Lists the library files built into `walnut`. `walnut library io.walh` prints one, and `walnut library --extract <dir>` writes them all into a folder, so an editor can open them. `walnut library --precompile` compiles every module into the build cache ahead of time, and `--into <folder>` also writes a copy to ship in a package (see [The precompiled standard library](#the-precompiled-standard-library)). `walnut library --verify [programs.wal]` checks the library's safe code (see [Safe code](#safe-code)) |
| `init` | Sets up a C++ compiler: on Windows it downloads a pinned compiler matching this `walnut` into `%LOCALAPPDATA%\walnut\toolchain` (checked with SHA-256), on Linux it installs `g++` with the package manager, in Termux on Android it installs Clang with `pkg`, on macOS it opens Apple's Command Line Tools installer. `--yes` doesn't ask, `--force` downloads on Windows even when another compiler is on `PATH`, `--status` shows the compiler in use, `--print-compiler` prints just its path, `--remove` deletes the download, `--no-precompile` skips precompiling the standard library afterwards. The compiler is picked from `--cxx`, then `WALNUT_CXX`, then the `walnut init` download, then `c++` on `PATH` |
| `help`, `-h`, `--help` | Shows the usage |

| Option | Meaning |
|---|---|
| `-o <path>` | Output path; with `build` on Windows, `.exe` is added when the path has no extension |
| `-O0`, `-O1`, `-O2`, `-O3`, `-Os` | Optimization (default `-O2`). With GCC, every level except `-O0` also gets `--param inline-unit-growth=150`: the generated C++ is made of many small functions, and GCC's default limit stops inlining them partway through a large file, which can make loops and container calls two to three times slower. Clang doesn't have this limit, so it gets no extra flag |
| `--virtual-tables` | Uses C++ virtual tables for virtual methods, instead of the type tags and `final` described in [Inheritance](#inheritance) |
| `--lto` | Optimizes the whole program at link time (`-flto`), so small functions from one part of the program can be inlined into another. Builds take longer; programs that call many small methods across modules run faster |
| `--native` | Compiles for the CPU of the computer doing the build (`-march=native`), so SIMD searches and sorts use every instruction it has. The program may not start on an older CPU |
| `--release` | `-O2` with `--lto`. That's usually faster than `-O3`: on the container benchmarks, `-O3` made loops over Walnut integers three to six times slower than `-O2` with GCC 13 |
| `-I <dir>` | Folder for `#include` |
| `-D <name>[=value]` | Defines a macro |
| `-M <dir>`, `--module-dir <dir>` | Folder searched by `import module.<name>` |
| `-L <dir>`, `-l <lib>` | Library folder and library to link: a Walnut library, or one for native code |
| `-c` | Makes an object file instead of a program |
| `--static`, `--lib` | Makes a static library |
| `--shared` | Makes a shared library |
| `--lib-dir <folder>` | Puts the shared libraries the program uses into this folder next to it, and makes the program find them there |
| `--no-prebuilt-std` | Compiles the standard library modules with the program instead of using their [precompiled copies](#the-precompiled-standard-library) |
| `--android <abi>`, `--android-kit <dir>`, `--ndk <dir>`, `--android-api <n>` | Builds for Android with the NDK and Walnut's Android kit; see [Building for Android](#building-for-android) |
| `--cxx <compiler>` | The C++ compiler to use |
| `--cxx-flag <flag>` | Passes a flag to the C++ compiler |
| `--runtime <dir>` | Where the Walnut runtime is |
| `--keep-cpp` | Keeps the generated C++ next to the program (builds without the cache) |
| `-S`, `--asm` | With `emit` or `build`: the assembly instead of C++ or a program |
| `--llvm-ir` | With `emit` or `build`: the LLVM IR (needs clang) |
| `-E`, `--preprocessed` | With `emit` or `build`: the Walnut source after the [preprocessor](#the-preprocessor) |
| `--preprocessed-cpp` | With `emit` or `build`: the generated C++ with every header pasted in |
| `--asm-syntax intel\|att` | Assembly syntax on x86 |
| `-fverbose-asm` | Lets the C++ compiler comment the assembly |
| `--asm-function <name>` | Only the assembly or IR of the functions with this name (repeatable) |
| `-u`, `--unbuffered` | Makes the program flush `cout` and `clog` after every write, like `python -u` (setting `WALNUT_UNBUFFERED=1` when it runs does the same) |
| `--no-cache` | Builds from scratch in a temporary folder, without the build cache |
| `--bake-constants <bits>` | Works out the `std::constants` values for `std::math::BigFloat` (pi, e, ln2, catalan and the rest) while compiling, to `<bits>` bits, and puts them in the program, so neither they nor the math functions that use them inside (`sin`, `exp`, `log` and the rest) compute them while running. A value asked for at more precision than was baked is still computed. Off unless asked, since it makes the program bigger; the digits are kept in the build cache, so only the first build at a precision pays for them. See [constants](Documentation/Library/constants.md#baking-bigfloat-constants) |
| `--bake-constants-digits <n>` | The same, with the precision given in decimal digits |
| `--random-seed <text>` | Makes `std::random` calls in `constexpr` code give the same values every build (also `WALNUT_RANDOM_SEED`); without it they're new each build, from the operating system's secure random source. See [random](Documentation/Library/random.md#while-compiling) |
| `-g` | Builds for a debugger, which then shows `.wal` lines (defaults to `-O0`) |
| `--debug-cpp` | Builds for a debugger that shows the generated C++ |
| `--line-map[=file]` | Writes which `.wal` line each block of C++ came from |
| `--no-warnings` | Hides warnings |
| `--warn-unused` | Warns about local variables that are defined but never used in their scope |
| `--errors <dest>`, `--warnings <dest>` | Sends errors or warnings to `stderr`, `stdout` or a file |
| `--tokens <file.txt>`, `--ast <file.txt>` | Writes the token list or syntax tree |
| `--time` | Shows how long each stage takes |
| `-v`, `--verbose` | Prints the C++ compiler command |
| `--check-bounds`, `--check-null`, `--check-overflow`, `--check-dangling`, `--check-parallel`, `--checks` | Runtime safety checks; see [Safety checks](#safety-checks) |
| `--check-loops[=n]`, `--check-recursion[=n]` | Stop a loop that goes round more than `n` times, or calls nested more than `n` deep; see [Safety checks](#safety-checks) |
| `--leak-check[=warn\|error]` | Lists memory from `new` that was never deleted when the program ends |
| `--gc` | Turns on the garbage collector |
| `--ownership` | Compile-time checks for moved, deleted and dangling values |
| `--safe` | `--checks`, `--leak-check` and `--ownership` together |

`-I`, `-D`, `-L` and `-l` also accept their value attached, as in `-Iinclude`.

Arguments after `--` go to the program.

### Unused variables

`--warn-unused` (off unless asked for) warns about every variable or array declared inside a function, constructor, destructor, operator or lambda that nothing in its scope ever reads or writes again:

```walnut
function main() -> int {
    int: total = 0;
    int: spare = 1;
    int: _later = 2;
    return total;
} end function main
```

`walnut check --warn-unused` reports `variable 'spare' is defined but never used`. Names starting with `_` are left alone, so `_later` is skipped, and so are function parameters, record fields, global variables and the files of the built-in library. A structured binding is reported only when none of its names are used. The flag works with `check`, `build`, `run` and `emit`, and editors that run `walnut check` can pass it too.

### Safety checks

Walnut programs are as fast as C++ by default, which also means a wrong index, a null pointer or a forgotten `delete` behaves the way it would in C++. Each safety feature below is off unless you ask for it, because each one makes the program slower or bigger. Turn them on while writing and testing, and leave them off for the final build, or keep the ones you want. These are options for the whole program; to hold particular functions and classes to stricter rules while compiling, mark them [`safe`](#safe-code).

| Flag | What it does | Cost |
|---|---|---|
| `--check-bounds` | Stops the program when an index reaches outside memory made with `new T[n]`, or into memory that was already deleted, or when `v[i]` on a `Vector`, `DynamicArray` or `SmallVector` is past the end. `[]` on those is the fast, unchecked, `noexcept` accessor, so this can't be caught; `at(i)` always checks and throws | Every `new` is recorded, and pointer indexing looks it up; a container `v[i]` compares the index with the size, once before a simple `for` loop instead of on every access |
| `--check-null` | Stops the program when `*p`, `p->` or `p[i]` uses a null or deleted pointer, and when something is deleted twice or wasn't made with `new` | Every `new` is recorded, and each dereference checks the pointer |
| `--check-overflow` | Stops the program when `+`, `-`, `*` or negation of fixed-width integers doesn't fit, or a cast clamps; constants that overflow or clamp become compile errors instead of warnings | A check after each of those operations and casts |
| `--check-dangling` | Stops the program when `*p`, `p->` or `p[i]` uses a pointer to a local variable of a function that has already returned | Each dereference compares the pointer with the stack |
| `--check-parallel` | Stops the program when `v[i]`, `v.data()` or a `for` loop reaches a collection's elements while a [parallel method](Documentation/Library/collections.md#parallel-methods) is changing them | Each `v[i]` reads the collection's busy flag |
| `--checks` | All five above | |
| `--check-loops[=n]` | Stops the program when one run of a loop goes round more than `n` times (100000000 if `n` is left out), since that usually means it's stuck. Each time the loop starts again the count starts again, so nested loops are fine. Setting `WALNUT_LOOP_LIMIT` when the program runs overrides `n` | A counter in each loop |
| `--check-recursion[=n]` | Stops the program when calls are nested more than `n` deep (10000 if `n` is left out), before the stack runs out; that's usually recursion that never reaches its base case. Setting `WALNUT_DEPTH_LIMIT` when the program runs overrides `n` | A counter in each function call |
| `--leak-check` | When the program ends, lists the memory from `new` that was never deleted, grouped by the line that made it. `--leak-check=error` also makes the program exit with code 3. Setting `WALNUT_LEAKS` to `off`, `warn` or `error` when the program runs overrides it | Every `new` is recorded |
| `--gc` | A garbage collector frees objects made with `new` once nothing points to them anymore. `delete` still works and frees them right away | Collection pauses, and every allocation is a little larger |
| `--ownership` | Compile-time checks; see below | Only compile time |
| `--safe` | `--checks`, `--leak-check` and `--ownership` | |

`--check-loops` and `--check-recursion` aren't part of `--checks` or `--safe`, because a program that really does loop for a long time or recurse deeply would be stopped. Turn them on when something seems to hang.

A runtime check stops the program with the `.wal` file and line, the way an uncaught exception does, and exit code 70. Every check except `--check-bounds` also records each line as it runs, which is what lets a crash such as a segmentation fault print the last `.wal` line that ran; `--check-bounds` on its own skips that, so it stays fast, and its errors still name their line:

```
walnut runtime error: shop.wal:7: index 5 is outside the 3 ints made with new (made at shop.wal:4)
```

```
walnut leak warning: 3 objects (72 bytes) made with new were never deleted
  shop.wal:10: new Node (3 times, 72 bytes)
```

**The garbage collector.** With `--gc`, objects made with `new` are collected when the program can no longer reach them. It looks for pointers in local variables, globals and other memory from `new`, and treats anything that looks like a pointer as one, so an object is sometimes kept a little longer than needed but never freed while in use. Destructors of collected objects run when they're collected, in no particular order, so a destructor shouldn't use other objects that may already be gone. Collection only happens while a single thread is running; while threads from `std::threading` run, or [audio streams](Documentation/Library/audio.md#the-audio-thread) or a [video player's event callback](Documentation/Library/video.md#events) can run Walnut code on their own threads, memory grows until they finish. Pointers hidden from it, such as a pointer stored only inside C or C++ code or written into a file, don't keep an object alive.

**Ownership checks.** `--ownership` looks at each function while compiling and reports:

- Using a variable after `std::move` gave its value away, and moving it a second time (`'data' is moved again, but it was already moved on line 5`). Assigning it a new value makes it usable again. Fields count too: after `std::move(self.items)` (or `this->items`, `box.items`, or `items` inside a method), using or moving that field again is an error until it gets a new value, and so is copying or passing the whole object while one of its fields is moved out.
- Using a pointer through `*`, `->` or `[]` after it was deleted, and deleting it a second time. This follows copies: after `int*: alias = p;` or `int&: r = *p;` (or `p->field`, `p[i]`), `delete p;` makes `*alias`, `r` and `delete alias;` errors too.
- Returning a reference to a local variable or by-value parameter, or a pointer to one (`return &value;`, or a pointer that was set to `&value`), including a field or element of one (`return local.field;` from a function returning a reference, `return &numbers[1];` for a local array).
- Using a pointer to a variable, or to one of its fields or elements, after the block that variable was declared in has ended.
- `delete` of something that wasn't made with `new`, such as `delete &value;` or a local array, and `delete` on memory from `new[]` (or `delete[]` on memory from `new`).
- Deleting the same field twice in one function (`delete self.p;` twice with no new value in between).
- As warnings: memory from `new` that a function never deletes, returns, stores or passes to another function, and a pointer that is given a new value while still holding memory from `new`.

```walnut
import module.io as io

function main() -> int {
    string: a = "hello";
    string: b = std::move(a);
    io::println(a);

    int*: q = nullptr;
    {
        int: inner = 5;
        q = &inner;
    }
    io::println(*q);
    return 0;
} end function main
```

`walnut check --ownership` reports:

```
[Semantic] moved.wal:6: 'a' is used after it was moved on line 5
[Semantic] moved.wal:13: 'q' points to 'inner' (declared on line 10), which no longer exists after its block ended
```

Pointers kept in a struct or class, including one pointing to the same type (`Node*: next;` inside `Node`), are normal and fine. What's reported is a pointer to a local variable stored somewhere that outlives that variable:

- `holder.field = &local;` or `list.push_back(&local);` (also `insert`, `emplace_back`, `push`, `add`, `append`, `set` and similar), where `holder` or `list` was declared in an outer block: using `*holder.field`, `holder.field->...`, `*list[i]`, or a pointer from `for (T*: p in list)` after the local's block has ended is an error. Giving the field a new value, or calling `list.clear()`, before that is fine.
- Returning a struct whose field points to a local of the function is an error.
- Storing the address of a local in a field of `this`, a global, or an object reached through a reference, pointer or parameter is a warning, since that object is still there after the function returns.

What the compile-time checks can't see (a pointer passed through several functions, kept in a container that's copied, or a pointer into a `Vector` that has since grown) is left to the runtime checks: `--check-null` catches memory from `new` used after it was deleted, through any pointer to it, and `--check-dangling` catches a pointer to a local variable used after its function returned. `--check-dangling` compares the pointer with the part of the stack still in use, so it catches the pointer when it's used in the function that called the one that returned, or anywhere above that, but not after a deeper call has reused that part of the stack.

The checks follow `if`, loops, `switch`, `break`, `continue`, `return` and `try`. When a variable is moved or deleted on only some of the paths, using it afterwards is a warning (`'s' may be used after it was moved: it is moved on line 20 on some of the paths that lead here`), and so is moving or deleting it again, and memory from `new` that is deleted on only some paths. A pointer passed to a function or stored somewhere else counts as handed off, so it's never reported as leaked; in [safe code](#safe-code) passing it to a function only lends it. Functions that use `goto` stop being checked at the `goto`. The library's own files aren't checked.

**Reading errors.** Each error names the file and line, says what is wrong and, where it can, how to fix it, then shows the line itself. A `^` marks the exact spot when Walnut knows it, so a forgotten `;` points at the end of the line that is missing it rather than at the next line:

```
[Parser] shop.wal:4: Syntax Error on line 4: Expected ';' at the end of this line, after the number '5'
Context: Variable declaration must end with a semicolon
  4 |     int: count = 5
    |                   ^
```

A call that matches no overload lists the candidates and why each one doesn't fit (too few arguments, an argument of the wrong type, a temporary passed to a `T&`), an unknown name or member suggests a close match (`did you mean 'count'?`), and a keyword used as a name, such as `arr` or `txt`, says which keyword it is another spelling of.

**The build cache.** `build` and `run` keep what they compile in a cache, so a build only redoes the work for what changed:
- The C++ for each Walnut file is compiled separately, several at once, and each compiled file is kept. A file whose generated C++ is unchanged isn't compiled again. Changing a function's body only recompiles its own file; changing what other files see (a signature, a class, a global) recompiles every file.
- The runtime header is precompiled once for each compiler and set of options, and so is each [standard library module](#the-precompiled-standard-library).
- C and C++ files named with `from` or on the command line, and `code` blocks, are kept too, and are recompiled when they or the headers they include change.
- The finished program is kept, so building or running an unchanged program only takes the time to check it.
- Nothing has to be set up: there are no build files, and headers never need compiling by hand.
- The cache is in `~/.cache/walnut` (`%LOCALAPPDATA%\walnut\cache` on Windows), or in the folder named by `WALNUT_CACHE_DIR`. Entries that haven't been used for 30 days are deleted, and `walnut clean` deletes everything.
- `--keep-cpp`, `--debug-cpp`, `--line-map` and `--no-cache` build the old way, as a single C++ file in a temporary folder.

### Profiling

`walnut profile main.wal` builds the program with timing added to your own code, runs it, and then reports where the time went: the slowest lines, the slowest functions and, for a program of several files, the time in each file. Arguments after `--` go to the program, as with `run`. The program's own output comes first, on standard output; the report follows on standard error.

```
walnut profile slow.wal

walnut profile: slow.wal spent 14.7 ms in your code (the run took 151.8 ms; the time spent measuring is taken out)

Slowest lines (the time each line takes itself; time in the standard library counts toward the line that called it)
      time        %       runs    per run  line
    4.2 ms    28.6%      28656     147 ns  slow.wal:8        return fib(n - 1) + fib(n - 2);
    3.8 ms    25.5%    3000000       1 ns  slow.wal:14       if (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') then {

Slowest functions (total counts the functions it calls; own is just its lines)
     total        %        own       calls   per call  function
    8.0 ms    54.6%     8.0 ms         300    26.8 us  count_vowels  (slow.wal:11)

Suggestions (the slowest parts first)

  slow.wal:11 in 'count_vowels' (300 calls, 54.6% of the time)
    'count_vowels' takes 'word' by value, which copies it on every call; it only reads it, so taking it as a const reference avoids the copy
    - function count_vowels(string: word) -> int {
    + function count_vowels(const string&: word) -> int {
```

A line's time is the time from when it starts to when the next line of your code starts, so it includes everything it calls in the standard library, but not the lines of your own functions it calls; those have their own rows. A function's total includes everything it calls, and its own time is just its lines. Timing every line makes the program slower while it's being profiled; walnut measures that cost when the program starts and takes it out of the numbers, so they're close to how long the program takes without profiling. They still vary a little from run to run, so compare runs rather than single numbers.

| Option | Does |
|---|---|
| `--top <n>` | How many rows each table shows (10 if left out) |
| `--function <name>` | Adds a line-by-line breakdown of that function (`Shape::area` or just `area`) and keeps only the suggestions for it. Can be given more than once |
| `--file <path>` | Adds a line-by-line breakdown of that file and keeps only the suggestions for it. Can be given more than once |
| `--report <file>` | Writes the report to a file instead of the terminal |
| `--json <file>` | Writes every line, function and suggestion as JSON, for editors (Canopy uses this) |
| `--suggest-out <file>` | Writes the suggestions to a file. A file ending in `.diff` or `.patch` gets just the changes, as a patch that `git apply` or `patch -p1` can use |
| `--annotate <file>` | Writes a copy of the main file with each line's time, share and runs in front of it |
| `--apply` | Makes the suggested changes that walnut can write out itself, saving each changed file as `<file>.bak` first |
| `--no-suggest` | Leaves the suggestions out |
| `--memory` | Also counts every allocation (see [Memory](#memory) below). Off unless asked, since it makes every allocation slower |
| `--complexity` | Also times every call of your functions against the size of its arguments, and shows how each one really grows (see [Measuring growth](#measuring-growth)). Off unless asked, since it makes every call slower |
| `--no-memory` | Turns `--memory` back off |

Suggestions only appear for the parts of the program that took a real share of the time. Some come with the change written out (`-` is the line now, `+` is the suggested line); the others explain what to change:

| Suggestion | When |
|---|---|
| Take a parameter as `const T&` | A string or class parameter is passed by value but only read |
| Loop with `const T&` | A `for (T: x in items)` loop copies each string or class element |
| `inline` | A small function that doesn't call itself is called very often |
| Remember results | A function calls itself more than once per call, like `fib` |
| `reserve` | A container from `std::collections` grows one item at a time in a loop, and the function never calls `reserve` |
| Build strings in place | A string is added to in a loop, or rebuilt with `s = s + ...` |
| Hardware ints | A busy loop does arithmetic on built-in ints, which never overflow because they're wider than the processor's own; `std::hardware_int32` and `std::hardware_int64` are faster when the values stay small |
| Work it out once | A loop condition calls a function every time round |
| A fixed type for `var` | A `var` always holds the same kind of value |
| Avoid `new` in a loop | `new` runs every time round a busy loop |
| Avoid throwing | A `throw` runs thousands of times |
| Reorder fields | A class or struct would be smaller with its fields in another order (see below) |

Only your own `.wal` files are timed; the standard library's time counts toward the line in your code that called it, and the precompiled standard library is used as it is.

The table rows are already the top *n* of each kind, slowest first, with each one's share of the total in the `%` column, so `--top 3` gives the three slowest lines, the three slowest functions and so on.

#### Memory

With `--memory`, the profile also counts every allocation the program makes, and shows it in bytes, KB, MB or GB. It's off unless asked, because every `new` and every container that grows then goes through a counting allocator, which slows allocation-heavy programs down a little and moves their timings:

```
Memory: 5.5 MB allocated in 80335 blocks; at most 277.4 KB was in use at once; 1.5 KB was still held when the program ended

Lines that allocate the most (memory the standard library asks for counts toward the line that called it)
 allocated        %     blocks  per block  most held  held at end  line
    5.1 MB    93.4%      80240       67 B   135.2 KB            -  m.wal:16          out.push_back("item " + std::core::to_string(i));
  367.8 KB    6.52%         11    33.4 KB   276.0 KB            -  m.wal:29          ps.push_back(Particle());

Functions that allocate the most (total counts the functions it calls; own is just its lines)
     total        %        own     blocks  function
    5.5 MB   100.0%   368.6 KB         23  main  (m.wal:21)
    5.1 MB    93.4%     5.1 MB      80241  build  (m.wal:13)
```

*allocated* is everything the line asked for over the whole run, *blocks* how many times it asked, *most held* the most of its memory that was in use at one time, and *held at end* what it still had when the program finished. A line that makes many small blocks is a good place for `reserve`, or for reusing one container instead of making a new one each time; memory still held at the end is normal for globals, but if it grows the longer a program runs, something is being added to and never cleared. Many allocations also raise the score of the `reserve`, `new` and string suggestions. With `--gc` the collector handles memory itself, so the memory part is left out.

#### Smaller classes

The compiler places each field after the one before it, adding unused bytes so that every field starts where its type needs it to. Putting the big fields first keeps the small ones packed together at the end, so the same fields can take less room. The profile checks every class and struct of your own that has two or more fields, and lists the ones that would be smaller. This part is always on, since it costs nothing while the program runs (each class is measured once as the program starts):

```
Classes that could be smaller (each field is placed after the one before it, and the compiler adds unused bytes so every field starts where its type needs it to)

  Particle (m.wal:4) takes 184 B per object, 18 B of it unused padding
    fields now:    alive, x, tag, y, visible, id
    better order:  x, y, id, tag, alive, visible  ->  168 B per object (16 B, 8.70% less; 15.3 MB less for a million of them)
    (--suggest-out writes this change and --apply makes it)
```

When each field is on its own line, and they're all in the same `public` or `private` part, `--suggest-out` and `--apply` reorder them for you; otherwise move them by hand. The values a class gives its fields are set in the new order, so check that none of them uses a field declared after it.

#### How the slowest functions grow

The report ends with an estimate of how the slowest functions' time and memory grow with the size of their input, *n*, like `O(n)` or `O(n^2)`; `walnut complexity` (below) explains each one. With `--complexity` it shows the measured growth next to the estimate.

### Complexity estimates

`walnut complexity main.wal` reads the program, without running it, and estimates how each function's time and memory grow as its input gets bigger:

```
walnut complexity sorts.wal

  function    time           memory         where
  fib         O(2^n)         O(n)           sorts.wal:4
                time: 'fib' calls itself 2 times with only slightly smaller values, so the calls multiply; remembering results it has already worked out brings this down to about O(n)
                memory: each call of 'fib' waits on the stack for the one it makes, up to about n deep
  search      O(log n)       O(1)           sorts.wal:9
                time: the loop on line 12 halves (or doubles) a value each time round, so it runs about log n times
  pairs       O(n^2)         O(1)           sorts.wal:20
                time: the loop on line 22 runs about n times
                time: the loop on line 23 runs about n times
  merge_sort  O(n log n)     O(n)           sorts.wal:30
                time: 'merge_sort' splits its input in half and calls itself on each part, doing O(n) work at each level (like merge sort)
                memory: 'tmp' gets an item each time round the loop on line 36
```

The estimate follows a few rules: a loop over a whole list, or up to a size or a parameter, runs about *n* times; a loop that halves or doubles a value runs about *log n* times; a loop with fixed numbers runs a fixed number of times; loops inside loops multiply; a call costs whatever the called function costs (unless every argument is a fixed value), and sorting costs *n log n*. A function that calls itself once with a smaller value runs about *n* times, one that splits its input in half runs about *log n* deep, and one that calls itself twice with only slightly smaller values grows exponentially. Memory counts containers that get an item every time round a loop, `resize` and `reserve` with a size that isn't fixed, and how deep a function's calls to itself go. Everything is measured in one *n*, the size of the input, so a function over two lists of different sizes still shows as `O(n^2)`, and it's an estimate: a loop that stops early, or a value that only looks like it's halved, can make the real growth smaller.

| Option | Does |
|---|---|
| `--function <name>` | Only that function (`Shape::area` or just `area`). Can be given more than once |
| `--file <path>` | Only the functions in that file. Can be given more than once |
| `--run` | Also builds and runs the program and measures each function (below). Takes the same build options as `walnut run` |
| `--json <file>` | Writes the estimates and their reasons as JSON, for editors |

#### Measuring growth

Reading the code can only guess: a loop that usually stops early, or a call that's cheap for the values it really gets, looks the same as one that isn't. `walnut complexity main.wal --run` (or `walnut profile main.wal --complexity`) builds and runs the program, and every time one of your functions is called it records how big each argument was, how long the call took, the most memory it held at once and how deep it went on calling itself. The size of an argument is its value for a number and its size for a list, a string or anything else with `size()` or `length()`. Then for each argument it tries the curves 1, log n, n, n log n, n², n² log n, n³ and 2ⁿ, keeps the one that fits the timings best, and uses the argument that fits best:

```
walnut complexity sorts.wal --run

            time                         memory
  function  estimated      measured      estimated      measured      where
  fib       O(2^n)         O(2^n)        O(n)           O(n)          sorts.wal:4
              measured: grows with 'n', measured over 23 sizes from 0 to 22
  search    O(log n)       O(log n)      O(1)           O(1)          sorts.wal:9
              measured: grows with 'v', measured over 30 sizes from 100 to 3000
  pairs     O(n^2)         O(n^2)        O(1)           O(1)          sorts.wal:20
              measured: grows with 'v', measured over 30 sizes from 100 to 3000
  main      O(2^n)         -             O(n)           -             sorts.wal:36
              measured: it has no arguments with a size (numbers, lists or strings) to measure it against
```

When the two disagree, a line says which one grows faster; the measurement is the one to trust, but only for the sizes the run used. To get a measurement, the program has to call the function with a range of sizes: at least four different ones, with the biggest at least four times the smallest. A function called with only one or two sizes says so instead. Timings on a busy computer jump around, so a function whose time barely changes is reported as `O(1)`, and curves that are close together (`n` and `n log n`, say) can swap places between runs.

### Benchmarks

`std::benchmark` is part of the core library, so it works without an `import`. It runs a function many times and reports how long one run takes:

```walnut
function main() -> int {
    long int: total = 0;
    std::benchmark("sum to 1000", [&]() -> void {
        for (long int: i = 0; i < 1000; ++i) { total += i; }
    });
    return 0;
} end function main
```

```
benchmark sum to 1000: 11.069 us per run (best 9.590 us, worst 697.563 us, 19203 runs)
```

| Call | Does |
|---|---|
| `std::benchmark(name, work)` | Runs `work` once to warm up, then as many times as fit in about a fifth of a second (at least once, at most a million times), prints a line like the one above to standard error and returns the result |
| `std::benchmark(name, work, runs)` | The same, with an exact number of runs |
| `std::benchmark(work)`, `std::benchmark(work, runs)` | The same without printing anything |

The result is a `std::BenchmarkResult` with `name`, `runs`, `total_ns`, `best_ns` and `worst_ns`, plus `average_ns()`, `runs_per_second()` and `to_string()`, so two versions can be compared in code:

```walnut
const std::BenchmarkResult: a = std::benchmark([&]() -> void { first_way(); });
const std::BenchmarkResult: b = std::benchmark([&]() -> void { second_way(); });
std::io::println(a.average_ns() < b.average_ns() ? "the first way is faster" : "the second way is faster");
```

The line goes to standard error so it doesn't mix with what the program prints. The best time is usually the most reliable number to compare, since the others include whatever else the computer was doing. For timing just one piece of a program, `std::time::measure` and `std::time::Stopwatch` in `module.time` are still there.

### Looking at the generated code

`walnut emit` prints the C++ that Walnut generates. These options print something else instead:

| Option | Prints | `build` writes |
|---|---|---|
| `-E`, `--preprocessed` | The Walnut source after the [preprocessor](#the-preprocessor) | `<input>.pp.wal` |
| `-S`, `--asm` | Assembly | `<input>.s` |
| `--llvm-ir` | LLVM IR, between the C++ and the assembly; needs clang (`--cxx clang++`) | `<input>.ll` |
| `--preprocessed-cpp` | The generated C++ with the runtime header and everything it includes pasted in | `<input>.ii` |

**`-E`** shows what the preprocessor did, like `cc -E` does for C: each `#include` is replaced by the file's contents between `// begin <file>` and `// end <file>` comments, macros are expanded, `#define` and the other directives are gone, and so are the lines of `#if` branches that weren't taken. The output is Walnut that compiles to the same program. Lines keep their indentation and stay on the lines they were on; comments and spacing that doesn't matter are dropped, and code a macro produced is spaced out evenly. `import`s stay as they are, since they aren't part of the preprocessor. It doesn't need a C++ compiler, and with several `.wal` files each one is printed in turn.

```walnut
#define SQUARE(x) ((x) * (x))

function main() -> int {
#ifdef DEBUG
    return SQUARE(2);
#else
    return SQUARE(3);
#endif
} end function main
```

`walnut emit -E main.wal` prints:

```
// main.wal
function main() -> int {

    return ((3) * (3));

} end function main
```

The other three show what the C++ compiler makes from the generated C++:

```
walnut emit -S game.wal                      # assembly to the terminal
walnut build -S -O3 game.wal                 # writes game.s
walnut emit --llvm-ir --cxx clang++ game.wal
walnut emit -S --asm-function shapes::area --asm-function main game.wal
```

- The code is compiled the way a build would compile it, so `-O0` to `-O3`, `-g`, the safety checks and `--cxx-flag` all change what you see.
- The standard library's own functions are left out, since they're [precompiled](#the-precompiled-standard-library) and not part of the program's code; templates from it that the program uses are still there. `--no-prebuilt-std` puts the whole library in. Code from [Walnut libraries](#libraries-and-object-files) the program links is left out the same way, and `code` blocks and C/C++ files aren't compiled at all.
- `--asm-syntax intel` gives Intel syntax (`mov rax, rdi`) instead of AT&T (`movq %rdi, %rax`), which is the compiler's default. It only applies to x86.
- `-fverbose-asm` has the compiler add comments that name the variables each instruction uses and quote the C++ lines.
- `--asm-function <name>` prints only the functions with that name, each under a comment with its Walnut name and its C++ name. The name can be `main`, `area`, `shapes::area`, `Rect::area` or `Rect::Rect` (a constructor); every overload and template instance with that name is printed. Give it more than once for several functions. When nothing has the name, `walnut` lists the program's functions. A function that's been inlined everywhere it's called has no code of its own, so it can be missing at `-O2` and `-O3`; `-O0` keeps every function.
- They work with `-c`, `--static` and `--shared` too, which show the code a library gets.
- `--preprocessed-cpp` is for looking into the runtime header; `-E` is the one for your own macros.

**Environment variables**
- `WALNUT_CXX`: the C++ compiler
- `WALNUT_RUNTIME_DIR`: the runtime folder
- `WALNUT_MODULE_PATH`: extra module folders
- `WALNUT_CACHE_DIR`: where the build cache is kept
- `WALNUT_AR`: the archiver `--static` uses (default: `ar` or `llvm-ar` next to the C++ compiler, or on `PATH`)
- `WALNUT_LIBCLANG`: the libclang library used to read C and C++ headers

## Left out on purpose

These C++ features aren't in Walnut, and aren't planned, because Walnut does the same job another way.

- **`enum class`.** Enums are always scoped, so plain `enum` already behaves like C++'s `enum class`.
- **`sizeof...(pack)`.** Use `countof(pack)`, which also counts arrays, strings and enumerators.
- **`= 0` for abstract methods.** Write `abstract` after the parameters instead, as in `function area() const abstract -> int;`.
- **C-style octal literals.** `017` is seventeen. Write `0o17` for octal.
