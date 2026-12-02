# constants

`constants` has mathematical constants such as `pi` and `e`, worked out to the full precision of whichever float type you ask for.

```walnut
import module.constants
```

Everything in `constants` is in the namespace `std::constants`. It uses [math](math.md), so importing `constants` also makes `std::math` available.

## Contents

1. [Using a constant](#using-a-constant)
2. [The constants](#the-constants)
3. [Constants while compiling](#constants-while-compiling)
4. [Baking BigFloat constants](#baking-bigfloat-constants)
5. [Errors](#errors)
6. [Differences from C++](#differences-from-c)

## Using a constant

Each constant is a function. Without a type it gives a `float`; with one it gives that type:

```walnut
import module.constants
import module.io

using std::constants::pi;

function main() -> int {
    float: p = pi();
    long double: q = pi<long double>();
    std::math::BigFloat: r = pi<std::math::BigFloat>();
    float: b = std::constants::bernoulli(4);
    std::io::println(pi<short float>(), " ", b);
    return 0;
} end function main
```

This prints `3.1415926535897933 -0.03333333333333333333333333333333333`. `q` has every digit a `long double` can hold, and `r` is worked out to the current `BigFloat` [precision](math.md#precision).

The type can be any float type, from `short short float` to `long long double`, or `std::math::BigFloat`.

## The constants

| Constants | |
|---|---|
| `pi`, `two_pi`, `half_pi`, `third_pi`, `quarter_pi`, `sixth_pi`, `pi_180` (`pi / 180`) | Multiples of pi |
| `inv_pi`, `two_inv_pi`, `inv_two_pi`, `inv_pi_180`, `sqrt_pi`, `inv_sqrt_pi`, `two_inv_sqrt_pi` | Reciprocals and roots of them |
| `e`, `inv_e`, `ln2`, `inv_ln2`, `ln10`, `inv_ln10` | e and logarithms |
| `sqrt2`, `inv_sqrt2`, `sqrt3`, `inv_sqrt3`, `sqrt5`, `inv_sqrt5` | Square roots |
| `phi`, `inv_phi`, `psi`, `silver_ratio`, `bronze_ratio`, `silver_constant` | The golden ratio, its conjugate `psi`, and their relatives |
| `euler_mascheroni`, `catalan`, `apery` (`zeta(3)`), `zeta2` (`zeta(2)`) | Other named constants |
| `bernoulli(n)`, `euler_number(n)`, `tangent_number(n)`, `secant_number(n)`, `stieltjes(n)`, `eulerian_number(n, k)` | Numbered sequences |
| `metallic_ratio(n)`, `inv_metallic_ratio(n)`, `metallic_mean(n)`, `inv_metallic_mean(n)`, `beraha(n)` | Numbered families of constants |

The numbered ones take an `unsigned long int` index: `bernoulli<long float>(10)`. `eulerian_number(n, k)` takes two, and counts the permutations of n items with k ascents.

## Constants while compiling

The named constants (every one in the table except the numbered ones) are `constexpr` for the built-in float types, including the hardware floats, so they work in `static_assert`, `constexpr` variables and template arguments, and cost nothing while the program runs:

```walnut
import module.constants
import module.io

constexpr float: tau = std::constants::two_pi<float>();
constexpr std::hardware_double: g = std::constants::euler_mascheroni<std::hardware_double>();
static_assert(tau > 6.28 && tau < 6.29, "tau");

function main() -> int {
    std::io::println(tau);
    std::io::println(g);
    return 0;
} end function main
```

This prints `6.2831853071795864769252867665590056` and `0.5772156649015329`. The compiler works each one out with Fizmo to 2048 bits and rounds it to the type you asked for.

`std::math::BigFloat` constants and the numbered ones are still worked out while the program runs, since a `BigFloat`'s precision is only chosen then and the numbered ones take an index that can be a variable.

## Baking BigFloat constants

A `BigFloat` constant is worked out the first time a thread asks for it at a precision, and kept for later calls at that precision or below. At thousands of digits that first call takes a while. `--bake-constants <bits>` (or `--bake-constants-digits <digits>`) makes the compiler work out every named constant to that precision and put the digits in the program, so asking for one is just a rounding:

```
walnut run --bake-constants-digits 5000 program.wal
```

- It's off unless asked, because it makes the program bigger (about the number of bits, divided by 8, in bytes, for each of the 36 named constants) and the first build at a new precision slower.
- The digits are kept in the build cache (in a `constants` folder), so later builds at the same precision don't work them out again. `--no-cache` works them out each time. A cache file that doesn't check out is ignored and worked out again.
- A program that asks for more precision than was baked works the constant out as usual, so a baked program never gives a less precise answer than an unbaked one. A baked value is only used when it rounds correctly to the precision asked for.
- Only the `std::constants` functions use the baked digits. Fizmo's own math functions (`sin`, `exp` and so on), which use some of these constants internally, still work them out the first time they need them.

## Errors

The index of a numbered constant is an `unsigned long int`, so `bernoulli(-1)` or `eulerian_number(3, -1)` is a compile-time error.

## Differences from C++

- Constants are functions: `pi()` and `pi<long double>()` instead of C++'s `std::numbers::pi` and `std::numbers::pi_v<long double>`.
- There are many more of them, and they work for every Walnut float width and `BigFloat`.
