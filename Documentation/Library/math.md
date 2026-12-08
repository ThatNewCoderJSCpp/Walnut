# math

`math` has the mathematical functions, for every float type, and three number types to use them with: `BigFloat`, `BigComplex` and `Complex<T>`. They are Fizmo's math library, used from Walnut as [C++ classes](../../documentation.md#using-c-classes).

```walnut
import module.math
```

Everything in `math` is in the namespace `std::math`.

## Contents

1. [A first example](#a-first-example)
2. [Which types the functions take](#which-types-the-functions-take)
3. [Basic functions](#basic-functions)
4. [Powers, roots and logarithms](#powers-roots-and-logarithms)
5. [Trigonometry](#trigonometry)
6. [Rounding and remainders](#rounding-and-remainders)
7. [Special functions](#special-functions)
8. [BigFloat](#bigfloat)
9. [BigComplex](#bigcomplex)
10. [Complex](#complex)
11. [While compiling](#while-compiling)
12. [Special results](#special-results)
13. [Errors](#errors)
14. [Differences from C++](#differences-from-c)

## A first example

```walnut
import module.math
import module.constants
import module.io

using std::math::sqrt;
using std::math::sin;
using std::constants::pi;

function main() -> int {
    float: hyp = sqrt(3.0 * 3.0 + 4.0 * 4.0);
    float: s = sin(pi() / 6.0);
    long float: precise = sqrt(2.0lf);
    std::io::println(hyp, " ", std::math::round(s * 100.0), " ", std::math::sqrt(16));
    return 0;
} end function main
```

This prints `5 50 4`. `precise` is the square root of 2 to about 72 digits, because `long float` is a 256-bit float.

## Which types the functions take

Each function works on:

- every float type, from `short short float` to `long long double`, and gives the same type back, worked out to that type's full precision;
- `BigFloat`, giving a `BigFloat` worked out to the current [precision](#precision);
- `Complex<T>` and `BigComplex`, giving a complex number back (except the real-only functions below);
- every integer type, which is turned into a `float` first, so `sqrt(16)` and `sin(1)` give a `float`.

- the [hardware floats](../../documentation.md#hardware-numbers) `std::hardware_float` and `std::hardware_double`, giving the same type back: the common functions call C's own, and the rest are worked out as `short float` and converted back.

`pow`, `atan2`, `log(x, base)`, `nth_root`, `fmod` and `remainder` take two numbers, and the two can be different types:

- when the first is a float, the result has its type and the second is converted to it, so `pow(x, 2.0)` and `pow(x, 2)` give a `short short float` for a `short short float` `x`, and a `std::hardware_float` for a `std::hardware_float` `x`;
- when the first is an integer and the second a float, the result has the float's type: `pow(2, x)`;
- when both are integers, they're turned into `float` as for the other functions.

The other functions that take several numbers need them all to be the same type.

These functions take only real numbers (floats, `BigFloat` or integers), not complex ones: `atan2` and `atan(y, x)`, `fmod`, `remainder`, `mod_floor`, `mod_euclid`, `hypot`, `radians`, `degrees`, `sign`, the inverse beta functions, the inverse regularized gamma functions, and the generalized Gaussian integral and moment.

## Basic functions

| Function | Gives |
|---|---|
| `abs(x)` | The absolute value. For a complex number, its magnitude, as a real number |
| `sign(x)` | `-1`, `0` or `1` |
| `min(a, b)`, `max(a, b)` | The smaller or larger of the two; any type with `<` |
| `clamp(x, lo, hi)` | `x`, moved into the range `lo` to `hi` |
| `lerp(a, b, t)` | `a + (b - a) * t`, the point a fraction `t` of the way from `a` to `b` |
| `hypot(x, y)` | `sqrt(x * x + y * y)` without overflowing on the way |
| `gcd(a, b)`, `lcm(a, b)` | The greatest common divisor and least common multiple of two integers, of the same integer type |
| `arg(z)`, `conj(z)` | A complex number's angle and its conjugate |
| `radians(degrees)`, `degrees(radians)` | Converts an angle |

## Powers, roots and logarithms

| Function | Gives |
|---|---|
| `sqrt(x)`, `cbrt(x)` | The square and cube root |
| `nth_root(x, n)` | The `n`th root; `n` is a `long int` or the same type as `x` |
| `pow(x, y)` | `x` to the power `y`; `y` is a `long int`, the same type as `x`, or another number type (see [above](#which-types-the-functions-take)) |
| `pow2(x)`, `pow10(x)` | 2 or 10 to the power `x` |
| `exp(x)`, `expm1(x)` | e to the power `x`, and that minus 1 (accurate for `x` near 0, complex `x` too) |
| `ln(x)` or `log(x)` | The natural logarithm |
| `log(x, base)` | The logarithm to any base |
| `log2(x)`, `log10(x)` | Base 2 and base 10 logarithms |
| `log1p(x)` | `ln(1 + x)`, accurate for `x` near 0, complex `x` too; for a complex `x` its branch cut is the real numbers below -1, like `ln`'s below 0 |

## Trigonometry

Angles are in radians.

| Functions | |
|---|---|
| `sin`, `cos`, `tan`, `csc`, `sec`, `cot` | Trigonometric functions |
| `arcsin`, `arccos`, `arctan`, `arccot`, `arcsec`, `arccsc` | Their inverses; `asin`, `acos`, `atan`, `acot`, `asec` and `acsc` are other names for them |
| `atan2(y, x)` or `atan(y, x)` | The angle of the point `(x, y)`, from `-pi` to `pi` |
| `sinh`, `cosh`, `tanh`, `csch`, `sech`, `coth` | Hyperbolic functions |
| `arcsinh`, `arccosh`, `arctanh`, `arccoth`, `arcsech`, `arccsch` | Their inverses; `asinh`, `acosh`, `atanh`, `acoth`, `asech` and `acsch` are other names for them |
| `sinc`, `normalized_sinc` | `sin(x) / x` and `sin(pi x) / (pi x)` |
| `gudermannian`, `inv_gudermannian` | The Gudermannian function and its inverse |

## Rounding and remainders

| Function | Gives |
|---|---|
| `floor(x)`, `ceiling(x)` (or `ceil(x)`) | Rounds down or up to a whole number |
| `round(x)` | Rounds to the nearest whole number, halves away from zero: `round(2.5)` is `3` |
| `trunc(x)` | Drops the fractional part: `trunc(-2.7)` is `-2` |
| `fractional_part(x)` | What `trunc` drops: `fractional_part(2.75)` is `0.75` |
| `fmod(x, y)` | The remainder of `x / y`, with the sign of `x` |
| `remainder(x, y)` | `x` minus the nearest multiple of `y` |
| `mod_floor(x, y)` | The remainder with the sign of `y` |
| `mod_euclid(x, y)` | The remainder that is never negative |

The rounding functions give a float of the same type, not an integer; `static_cast` turns the result into an integer.

## Special functions

| Group | Functions |
|---|---|
| Gamma | `gamma`, `log_gamma`, `log_abs_gamma`, `factorial`, `digamma`, `trigamma`, `polygamma(x, n)`, `harmonic`, `beta(a, b)`, `log_beta`, `log_abs_beta` |
| Incomplete gamma | `lower_incomplete_gamma(a, x)`, `upper_incomplete_gamma(a, x)`, `regularized_gamma_p(a, x)`, `regularized_gamma_q(a, x)`, `inverse_regularized_gamma_p(a, p)`, `inverse_regularized_gamma_q(a, q)` |
| Incomplete beta | `incomplete_beta(x, a, b)`, `regularized_beta(x, a, b)`, `regularized_beta_complement(x, a, b)`, `inverse_regularized_beta(p, a, b)`, `inverse_regularized_beta_complement(q, a, b)` |
| Counting | `rising_pochhammer(x, n)`, `falling_pochhammer(x, n)`, `permutation(n, k)`, `combination(n, k)` |
| Error functions | `erf`, `erfc`, `erfi`, `inv_erf`, `inv_erfc`, `inv_erfi`, `generalized_erf(a, b)`, `generalized_erfc(a, b)`, `generalized_gaussian_integral(a, b)`, `generalized_gaussian_moment(a, b, c)` |
| Zeta and related | `riemann_zeta`, `riemann_xi`, `riemann_chi`, `dirichlet_eta`, `dirichlet_lambda`, `dirichlet_beta`, `hurwitz_zeta(s, a)`, `legendre_chi(s, x)`, `lerch_transcendent(z, s, a)` |
| Polylogarithms | `dilogarithm`, `trilogarithm`, `polylog(s, x)`, `rogers_l`, `rogers_l_normalized`, `spence_function`, `spence_integral`, `clausen(x, n)`, `clausen_integral` |
| Exponential and trigonometric integrals | `exp_integral`, `exp_integral_generalized(x, n)`, `log_integral`, `log_integral_generalized(x, n)`, `sin_integral`, `cos_integral`, `sinh_integral`, `cosh_integral`, `fresnel_c`, `fresnel_s` |
| Lambert W | `lambert_w`, `lambert_w0`, `lambert_wm1`, `lambert_w(x, branch)` |
| Airy and Scorer | `airy_ai`, `airy_bi`, `scorer_gi`, `scorer_hi` |
| Elliptic integrals | `elliptic_k(m)`, `elliptic_e(m)`, `elliptic_e(phi, m)`, `elliptic_f(phi, m)`, `elliptic_pi(n, m)`, `elliptic_pi(n, phi, m)` |
| Carlson forms | `carlson_rc(x, y)`, `carlson_rf(x, y, z)`, `carlson_rd(x, y, z)`, `carlson_rg(x, y, z)`, `carlson_rj(x, y, z, p)` |
| Jacobi elliptic functions | `jacobi_am(u, m)`, and `jacobi_sn`, `jacobi_cn`, `jacobi_dn`, `jacobi_ns`, `jacobi_nc`, `jacobi_nd`, `jacobi_sc`, `jacobi_sd`, `jacobi_cs`, `jacobi_cd`, `jacobi_ds`, `jacobi_dc`, all `(u, m)` |
| Polynomials | `chebyshev_t(x, n)`, `chebyshev_u(x, n)`, `chebyshev_v(x, n)`, `chebyshev_w(x, n)`, `legendre_p(x, n)`, `legendre_q(x, n)`, `fibonacci_polynomial(x, n)`, `lucas_polynomial(x, n)` |
| Fibonacci and Lucas | `fibonacci(x)` and `lucas(x)`, the Fibonacci and Lucas numbers continued to every real x (real only) |
| Debye | `debye(x, n)`, `debye_integral(x, n)`, `debye_tail(x, n)` |

A parameter written `n` above is a `long int`; the others have the type of the first argument.

The incomplete beta functions take `x` first. For floats and `BigFloat` they need `x` from `0` to `1` and positive `a` and `b`, and give `nan` otherwise. For complex numbers they take any `z`, `a` and `b`: outside that range the result is the analytic continuation, with `z^a` and `(1 - z)^b` on their principal branches, so a real `z` above `1` gives the value just below the real axis and one below `0` the value just above it.

## BigFloat

A `BigFloat` is a float with as many bits as you ask for. Every `BigFloat` calculation is rounded to the current precision, which starts at 53 bits (about 15 digits) and is changed with `set_precision` or `set_digits`.

```walnut
import module.math
import module.io

using std::math::BigFloat;

function main() -> int {
    std::math::set_digits(50);
    BigFloat: two(2);
    BigFloat: root = std::math::sqrt(two);
    std::io::println(root);
    std::io::println(root.to_string(10), " ", root * root - 2 < BigFloat("1e-45"));
    BigFloat: third = 1 / BigFloat(3);
    std::io::println(static_cast<float>(third + 1));
    return 0;
} end function main
```

This prints the square root of 2 to 50 digits, then `1.414213562 1`, then `1.333333333333333333333333333333333`.

| | |
|---|---|
| `BigFloat()`, `BigFloat(n)`, `BigFloat(x)` | Zero, an integer (up to `long int`), or a `float`, `long float`, `long long float`, `long double` or `long long double`, exactly |
| `BigFloat(digits)` | Reads a `string` such as `"3.25"` or `"-1e-40"`. It has to be written out, as `BigFloat("...")` |
| `to_string()`, `to_string(n)` | The number in decimal, with all the current digits or rounded to `n` digits |
| `is_zero()`, `is_negative()`, `is_positive()`, `is_integer()`, `is_finite()`, `is_infinite()`, `is_nan()` | Tests |
| `sign()`, `abs()` | `-1`, `0` or `1`, and the absolute value |
| `+`, `-`, `*`, `/`, `+=`, `-=`, `*=`, `/=`, `==`, `!=`, `<`, `>`, `<=`, `>=` | Arithmetic and comparisons, with another `BigFloat` or with an integer or float on either side |
| `static_cast<T>(x)` | The nearest value of a float type `T` |

`std::io::println` and `<<` write a `BigFloat` with `to_string()`.

### Precision

| Function | Does |
|---|---|
| `set_precision(bits)` | Sets the precision in bits, at least 2 |
| `set_digits(digits)` | Sets the precision to enough bits for that many decimal digits |
| `precision()`, `digits()` | The current precision in bits and in decimal digits |

The precision belongs to the thread that sets it: each thread starts at 53 bits. It applies to `BigComplex` too.

## BigComplex

A `BigComplex` is a complex number with a `BigFloat` real and imaginary part.

```walnut
import module.math
import module.io

using std::math::BigFloat;
using std::math::BigComplex;

function main() -> int {
    BigComplex: z(BigFloat(1), BigFloat(2));
    BigComplex: w = z * z;
    BigComplex: unit = std::math::exp(BigComplex::i());
    std::io::println(w, " ", w.real(), " ", w.magnitude().to_string(5));
    return 0;
} end function main
```

This prints `(-3, 4) -3 5`.

| | |
|---|---|
| `BigComplex()`, `BigComplex(re)`, `BigComplex(re, im)` | From `BigFloat`s, or from a `long int` or `float`s |
| `BigComplex::i()` | The imaginary unit |
| `BigComplex::polar(magnitude, angle)` | From polar coordinates |
| `real()`, `imaginary()`, `magnitude()`, `argument()`, `conjugate()` | The parts |
| `to_string()`, `to_string(n)` | The number as `(re, im)` |
| `is_zero()`, `is_real()`, `is_imaginary()`, `is_finite()` | Tests |
| `+`, `-`, `*`, `/`, `+=`, `-=`, `*=`, `/=`, `==`, `!=` | Arithmetic, with another `BigComplex` or with an integer or float on either side |

## Complex

`Complex<T>` is a complex number whose parts have the float type `T`.

```walnut
import module.math
import module.io

using std::math::Complex;

function main() -> int {
    Complex<float>: c(3.0, 4.0);
    std::io::println(c, " ", c.magnitude(), " ", c * 2.0, " ", std::math::sqrt(Complex<float>(-4.0)));
    return 0;
} end function main
```

This prints `3 + 4i 5 6 + 8i 2i`.

| | |
|---|---|
| `Complex<T>()`, `Complex<T>(re)`, `Complex<T>(re, im)` | From parts of type `T` |
| `Complex<T>::i()`, `Complex<T>::polar(magnitude, angle)` | The imaginary unit, and from polar coordinates |
| `real()`, `imaginary()`, `magnitude()`, `magnitude_squared()`, `argument()`, `conjugate()`, `reciprocal()` | The parts |
| `to_string()` | The number as `re + imi` |
| `is_zero()`, `is_real()`, `is_imaginary()`, `is_finite()` | Tests |
| `+`, `-`, `*`, `/`, `+=`, `-=`, `*=`, `/=`, `==`, `!=` | Arithmetic; `+`, `-`, `*` and `/` also take a `T` on the right |

## While compiling

These functions are `constexpr`, so they work in `constexpr` values, `static_assert`, array sizes and template arguments: `abs`, `floor`, `ceiling` (and `ceil`), `round`, `trunc`, `sqrt`, `cbrt`, `hypot`, `exp`, `ln` (and `log(x)`), `log(x, base)`, `log2`, `log10`, `sin`, `cos`, `tan`, `sinh`, `cosh`, `tanh`, `pow` and `fmod`. They work on every built-in float width and on integers, and give the same result the program gets when it runs. The other functions, and `BigFloat`, `BigComplex` and `Complex`, only run in the program.

```walnut
import module.math
import module.io

constexpr float: root = std::math::sqrt(2.0);
constexpr float: wave = std::math::sin(0.5) + std::math::cos(0.5);
constexpr int: steps = static_cast<int>(std::math::ceiling(std::math::log10(12345.0)));

static_assert(steps == 5, "worked out while compiling");

function main() -> int {
    array[steps] float: digits;
    std::io::println(root, " ", countof(digits));
    return 0;
} end function main
```

This prints `1.414213562373095048801688724209698 5`.

## Special results

Walnut floats have special values instead of errors, and the functions use them: `sqrt(-1.0)` is `nan`, and `ln(0.0)` is `undefined`. `is_finite()` and the other float tests check for them. A complex function gives the complex answer instead: `sqrt(Complex<float>(-1.0))` is `1i`.

## Errors

These stop the program with a runtime error:

- `set_precision` below 2 bits, or `set_digits` below 1 digit;
- `BigFloat("...")` with text that isn't a number;
- `to_string(n)` with `n` below 1;

## Differences from C++

- The functions work on every Walnut float width, `BigFloat` and complex numbers, not only `float`, `double` and `long double`.
- Integers are turned into `float`, Walnut's 128-bit float, instead of `double`.
- `ln` is the natural logarithm, and `log(x)` is another name for it. `log(x, base)` takes a base.
- The inverse trigonometric functions are `arcsin` and so on; the short names `asin`, `acos`, `atan`, `acot`, `asec`, `acsc`, `asinh`, `acosh`, `atanh`, `acoth`, `asech` and `acsch` work too.
- Constants such as `pi` and `e` are in their own module, [constants](constants.md).
- `round` rounds halves away from zero, like C++'s `std::round`; `ceiling` is also called `ceil`.

## Reference

Every public name in `math`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::math`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `sin<T>` | `(const T&: x)` | `float`<br>`T` | Sine |
| `cos<T>` | `(const T&: x)` | `float`<br>`T` | Cosine |
| `tan<T>` | `(const T&: x)` | `float`<br>`T` | Tangent |
| `csc<T>` | `(const T&: x)` | `float`<br>`T` | Cosecant, 1 / sin |
| `sec<T>` | `(const T&: x)` | `float`<br>`T` | Secant, 1 / cos |
| `cot<T>` | `(const T&: x)` | `float`<br>`T` | Cotangent, 1 / tan |
| `sinh<T>` | `(const T&: x)` | `float`<br>`T` | Hyperbolic sine |
| `cosh<T>` | `(const T&: x)` | `float`<br>`T` | Hyperbolic cosine |
| `tanh<T>` | `(const T&: x)` | `float`<br>`T` | Hyperbolic tangent |
| `csch<T>` | `(const T&: x)` | `float`<br>`T` | Hyperbolic cosecant |
| `sech<T>` | `(const T&: x)` | `float`<br>`T` | Hyperbolic secant |
| `coth<T>` | `(const T&: x)` | `float`<br>`T` | Hyperbolic cotangent |
| `arcsin<T>` | `(const T&: x)` | `float`<br>`T` | Inverse sine |
| `arccos<T>` | `(const T&: x)` | `float`<br>`T` | Inverse cosine |
| `arctan<T>` | `(const T&: x)` | `float`<br>`T` | Inverse tangent |
| `arccot<T>` | `(const T&: x)` | `float`<br>`T` | Inverse cotangent |
| `arcsec<T>` | `(const T&: x)` | `float`<br>`T` | Inverse secant |
| `arccsc<T>` | `(const T&: x)` | `float`<br>`T` | Inverse cosecant |
| `arcsinh<T>` | `(const T&: x)` | `float`<br>`T` | Inverse hyperbolic sine |
| `arccosh<T>` | `(const T&: x)` | `float`<br>`T` | Inverse hyperbolic cosine |
| `arctanh<T>` | `(const T&: x)` | `float`<br>`T` | Inverse hyperbolic tangent |
| `arccoth<T>` | `(const T&: x)` | `float`<br>`T` | Inverse hyperbolic cotangent |
| `arcsech<T>` | `(const T&: x)` | `float`<br>`T` | Inverse hyperbolic secant |
| `arccsch<T>` | `(const T&: x)` | `float`<br>`T` | Inverse hyperbolic cosecant |
| `exp<T>` | `(const T&: x)` | `float`<br>`T` | eˣ |
| `ln<T>` | `(const T&: x)` | `float`<br>`T` | The natural log |
| `log2<T>` | `(const T&: x)` | `float`<br>`T` | The base-2 log |
| `log10<T>` | `(const T&: x)` | `float`<br>`T` | The base-10 log |
| `sqrt<T>` | `(const T&: x)` | `float`<br>`T` | The square root |
| `cbrt<T>` | `(const T&: x)` | `float`<br>`T` | The cube root |
| `pow2<T>` | `(const T&: x)` | `float`<br>`T` | 2ˣ |
| `pow10<T>` | `(const T&: x)` | `float`<br>`T` | 10ˣ |
| `log1p<T>` | `(const T&: x)` | `float`<br>`T` | ln(1 + x), accurate for small `x` |
| `expm1<T>` | `(const T&: x)` | `float`<br>`T` | eˣ − 1, accurate for small `x` |
| `sinc<T>` | `(const T&: x)` | `float`<br>`T` | sin(x) / x |
| `normalized_sinc<T>` | `(const T&: x)` | `float`<br>`T` | sin(πx) / (πx) |
| `gudermannian<T>` | `(const T&: x)` | `float`<br>`T` | The Gudermannian function |
| `inv_gudermannian<T>` | `(const T&: x)` | `float`<br>`T` | The inverse Gudermannian function |
| `erf<T>` | `(const T&: x)` | `float`<br>`T` | The error function |
| `erfc<T>` | `(const T&: x)` | `float`<br>`T` | 1 − erf(x) |
| `erfi<T>` | `(const T&: x)` | `float`<br>`T` | The imaginary error function |
| `inv_erf<T>` | `(const T&: x)` | `float`<br>`T` | The inverse of erf |
| `inv_erfc<T>` | `(const T&: x)` | `float`<br>`T` | The inverse of erfc |
| `inv_erfi<T>` | `(const T&: x)` | `float`<br>`T` | The inverse of erfi |
| `gamma<T>` | `(const T&: x)` | `float`<br>`T` | The gamma function Γ(x) |
| `log_gamma<T>` | `(const T&: x)` | `float`<br>`T` | ln Γ(x) |
| `log_abs_gamma<T>` | `(const T&: x)` | `float`<br>`T` | ln \|Γ(x)\| |
| `factorial<T>` | `(const T&: x)` | `float`<br>`T` | x! = Γ(x + 1) |
| `digamma<T>` | `(const T&: x)` | `float`<br>`T` | ψ(x), the derivative of ln Γ |
| `trigamma<T>` | `(const T&: x)` | `float`<br>`T` | ψ′(x) |
| `harmonic<T>` | `(const T&: x)` | `float`<br>`T` | The harmonic number Hₓ |
| `riemann_zeta<T>` | `(const T&: x)` | `float`<br>`T` | The Riemann zeta function ζ(s) |
| `riemann_xi<T>` | `(const T&: x)` | `float`<br>`T` | The Riemann ξ function |
| `riemann_chi<T>` | `(const T&: x)` | `float`<br>`T` | The factor χ(s) in the functional equation ζ(s) = χ(s) ζ(1 − s) |
| `dirichlet_eta<T>` | `(const T&: x)` | `float`<br>`T` | The Dirichlet eta function η(s) |
| `dirichlet_lambda<T>` | `(const T&: x)` | `float`<br>`T` | The Dirichlet lambda function λ(s) |
| `dirichlet_beta<T>` | `(const T&: x)` | `float`<br>`T` | The Dirichlet beta function β(s) |
| `dilogarithm<T>` | `(const T&: x)` | `float`<br>`T` | Li₂(x) |
| `trilogarithm<T>` | `(const T&: x)` | `float`<br>`T` | Li₃(x) |
| `rogers_l<T>` | `(const T&: x)` | `float`<br>`T` | Rogers' dilogarithm L(x) |
| `rogers_l_normalized<T>` | `(const T&: x)` | `float`<br>`T` | Rogers' dilogarithm scaled so L(1) = 1 |
| `spence_function<T>` | `(const T&: x)` | `float`<br>`T` | Spence's function |
| `spence_integral<T>` | `(const T&: x)` | `float`<br>`T` | Spence's integral |
| `airy_ai<T>` | `(const T&: x)` | `float`<br>`T` | The Airy function Ai |
| `airy_bi<T>` | `(const T&: x)` | `float`<br>`T` | The Airy function Bi |
| `scorer_gi<T>` | `(const T&: x)` | `float`<br>`T` | Scorer's function Gi |
| `scorer_hi<T>` | `(const T&: x)` | `float`<br>`T` | Scorer's function Hi |
| `elliptic_k<T>` | `(const T&: x)` | `float`<br>`T` | The complete elliptic integral of the first kind K(k) |
| `elliptic_e<T>` | `(const T&: x)`<br>`(const T&: x, const T&: y)` | `float`<br>`T` | The complete elliptic integral of the second kind E(k) |
| `lambert_w<T>` | `(const T&: x)`<br>`(const T&: x, long int: n)` | `float`<br>`T` | The Lambert W function |
| `lambert_w0<T>` | `(const T&: x)` | `float`<br>`T` | The principal branch W₀ |
| `lambert_wm1<T>` | `(const T&: x)` | `float`<br>`T` | The lower branch W₋₁ |
| `fresnel_c<T>` | `(const T&: x)` | `float`<br>`T` | The Fresnel integral C |
| `fresnel_s<T>` | `(const T&: x)` | `float`<br>`T` | The Fresnel integral S |
| `sin_integral<T>` | `(const T&: x)` | `float`<br>`T` | The sine integral Si |
| `cos_integral<T>` | `(const T&: x)` | `float`<br>`T` | The cosine integral Ci |
| `sinh_integral<T>` | `(const T&: x)` | `float`<br>`T` | The hyperbolic sine integral Shi |
| `cosh_integral<T>` | `(const T&: x)` | `float`<br>`T` | The hyperbolic cosine integral Chi |
| `exp_integral<T>` | `(const T&: x)` | `float`<br>`T` | The exponential integral Ei |
| `log_integral<T>` | `(const T&: x)` | `float`<br>`T` | The logarithmic integral li |
| `clausen_integral<T>` | `(const T&: x)` | `float`<br>`T` | The Clausen function Cl₂ |
| `floor<T>` | `(const T&: x)` | `float`<br>`T` | Rounded down |
| `ceiling<T>` | `(const T&: x)` | `float`<br>`T` | Rounded up |
| `round<T>` | `(const T&: x)` | `float`<br>`T` | Rounded to the nearest whole number |
| `trunc<T>` | `(const T&: x)` | `float`<br>`T` | Rounded toward zero |
| `fractional_part<T>` | `(const T&: x)` | `float`<br>`T` | x − floor(x) |
| `log<T>` | `(const T&: x)`<br>`(const T&: x, const T&: y)`<br>`(const T&: x, const U&: y)` | `float`<br>`T`<br>`U` | The natural log, or the log in `base` |
| `asin<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arcsin` |
| `acos<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arccos` |
| `atan<T>` | `(const T&: x)`<br>`(const T&: y, const T&: x)` | `float`<br>`T` | The same as `arctan`; with two arguments, the same as `atan2` |
| `asinh<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arcsinh` |
| `acosh<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arccosh` |
| `atanh<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arctanh` |
| `asec<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arcsec` |
| `acsc<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arccsc` |
| `acot<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arccot` |
| `asech<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arcsech` |
| `acsch<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arccsch` |
| `acoth<T>` | `(const T&: x)` | `float`<br>`T` | The same as `arccoth` |
| `ceil<T>` | `(const T&: x)` | `float`<br>`T` | The same as `ceiling` |
| `atan2<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, const U&: y)` | `float`<br>`T`<br>`U` | The angle of the point (x, y), from −π to π |
| `pow<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, const U&: y)`<br>`(const T&: x, long int: n)` | `float`<br>`T`<br>`U` | `x` to the power `y` |
| `nth_root<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, const U&: y)`<br>`(const T&: x, unsigned long int: n)` | `float`<br>`T`<br>`U` | The `n`th root |
| `fmod<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, const U&: y)` | `float`<br>`T`<br>`U` | The remainder of x / y, with the sign of `x` |
| `remainder<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, const U&: y)` | `float`<br>`T`<br>`U` | `x` minus the nearest multiple of `y` |
| `mod_floor<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The remainder with the sign of `y` |
| `mod_euclid<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The remainder that is never negative |
| `generalized_erf<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | erf(x) − erf(base), accurate even when the two are close |
| `generalized_erfc<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | erfc(x) − erfc(base), the same as −generalized_erf |
| `beta<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The beta function B(a, b) |
| `log_beta<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | ln B(a, b) |
| `log_abs_beta<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | ln \|B(a, b)\| |
| `legendre_chi<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | Legendre's chi function χₛ(x) |
| `hurwitz_zeta<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The Hurwitz zeta function ζ(s, a) |
| `polylog<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The polylogarithm Liₛ(x) |
| `carlson_rc<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | Carlson's elliptic integral R_C(x, y) |
| `elliptic_f<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The incomplete elliptic integral of the first kind F(φ, k) |
| `elliptic_pi<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | The elliptic integral of the third kind Π |
| `jacobi_am<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The Jacobi amplitude am(u, k) |
| `jacobi_sn<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The Jacobi elliptic function sn |
| `jacobi_cn<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The Jacobi elliptic function cn |
| `jacobi_dn<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The Jacobi elliptic function dn |
| `jacobi_ns<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | 1 / sn |
| `jacobi_nc<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | 1 / cn |
| `jacobi_nd<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | 1 / dn |
| `jacobi_sc<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | sn / cn |
| `jacobi_sd<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | sn / dn |
| `jacobi_cs<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | cn / sn |
| `jacobi_cd<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | cn / dn |
| `jacobi_ds<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | dn / sn |
| `jacobi_dc<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | dn / cn |
| `generalized_gaussian_integral<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | ∫₀^∞ exp(−rate · tˢʰᵃᵖᵉ) dt, the zeroth moment |
| `regularized_gamma_p<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The regularized lower incomplete gamma function P(a, x) |
| `regularized_gamma_q<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The regularized upper incomplete gamma function Q(a, x) = 1 − P |
| `lower_incomplete_gamma<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | γ(a, x) |
| `upper_incomplete_gamma<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | Γ(a, x) |
| `inverse_regularized_gamma_p<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The `x` with P(a, x) = p |
| `inverse_regularized_gamma_q<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | The `x` with Q(a, x) = q |
| `rising_pochhammer<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, unsigned long int: n)` | `float`<br>`T` | The rising factorial x(x + 1)…(x + n − 1) |
| `falling_pochhammer<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, unsigned long int: n)` | `float`<br>`T` | The falling factorial x(x − 1)…(x − n + 1) |
| `permutation<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, unsigned long int: n)` | `float`<br>`T` | The number of ordered picks of k from n |
| `combination<T>` | `(const T&: x, const T&: y)`<br>`(const T&: x, unsigned long int: n)` | `float`<br>`T` | n choose k |
| `polygamma<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The `n`th derivative of digamma |
| `chebyshev_t<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Chebyshev polynomial of the first kind Tₙ(x) |
| `chebyshev_u<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Chebyshev polynomial of the second kind Uₙ(x) |
| `chebyshev_v<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Chebyshev polynomial of the third kind Vₙ(x) |
| `chebyshev_w<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Chebyshev polynomial of the fourth kind Wₙ(x) |
| `fibonacci<T>` | `(const T&: x)` | `float`<br>`T` | The Fibonacci number Fₓ, for real `x` too |
| `lucas<T>` | `(const T&: x)` | `float`<br>`T` | The Lucas number Lₓ |
| `fibonacci_polynomial<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Fibonacci polynomial Fₙ(x) |
| `lucas_polynomial<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Lucas polynomial Lₙ(x) |
| `legendre_p<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Legendre function of the first kind Pₙ(x) |
| `legendre_q<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Legendre function of the second kind Qₙ(x) |
| `exp_integral_generalized<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The generalized exponential integral Eₙ(x) |
| `log_integral_generalized<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The generalized logarithmic integral |
| `clausen<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Clausen function Clₙ(x) |
| `debye<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The Debye function Dₙ(x) |
| `debye_integral<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The integral in the Debye function, from 0 to x |
| `debye_tail<T>` | `(const T&: x, unsigned long int: n)` | `float`<br>`T` | The integral in the Debye function, from x to ∞ |
| `lerch_transcendent<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | The Lerch transcendent Φ(z, s, a) |
| `carlson_rf<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | Carlson's elliptic integral R_F(x, y, z) |
| `carlson_rd<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | Carlson's elliptic integral R_D(x, y, z) |
| `carlson_rg<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | Carlson's elliptic integral R_G(x, y, z) |
| `generalized_gaussian_moment<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | ∫₀^∞ tᵖᵒʷᵉʳ exp(−rate · tˢʰᵃᵖᵉ) dt |
| `regularized_beta<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | The regularized incomplete beta function Iₓ(a, b) |
| `regularized_beta_complement<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | 1 − Iₓ(a, b) |
| `incomplete_beta<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | The incomplete beta function Bₓ(a, b) |
| `inverse_regularized_beta<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | The `x` with Iₓ(a, b) = p |
| `inverse_regularized_beta_complement<T>` | `(const T&: x, const T&: y, const T&: z)` | `float`<br>`T` | The `x` with 1 − Iₓ(a, b) = q |
| `carlson_rj<T>` | `(const T&: x, const T&: y, const T&: z, const T&: w)` | `float`<br>`T` | Carlson's elliptic integral R_J(x, y, z, p) |
| `abs<T>` | `(const T&: x)`<br>`(const Complex<T>&: z)`<br>`(const BigComplex&: z)` | `T`<br>`BigFloat` | The absolute value; for a complex number, its magnitude |
| `arg<T>` | `(const Complex<T>&: z)`<br>`(const BigComplex&: z)` | `T`<br>`BigFloat` | A complex number's angle |
| `conj<T>` | `(const Complex<T>&: z)`<br>`(const BigComplex&: z)` | `Complex<T>`<br>`BigComplex` | A complex number's conjugate |
| `min<T>` | `(const T&: a, const T&: b)` | `T` | The smaller |
| `max<T>` | `(const T&: a, const T&: b)` | `T` | The larger |
| `clamp<T>` | `(const T&: x, const T&: lo, const T&: hi)` | `T` | `x` moved into the range `lo` to `hi` |
| `gcd<T>` | `(const T&: a, const T&: b)` | `T` | The greatest common divisor |
| `lcm<T>` | `(const T&: a, const T&: b)` | `T` | The least common multiple |
| `sign<T>` | `(const T&: x)` | `T` | −1, 0 or 1 |
| `hypot<T>` | `(const T&: x, const T&: y)` | `float`<br>`T` | √(x² + y²), without overflowing |
| `lerp<T>` | `(const T&: a, const T&: b, const T&: t)` | `T` | `a + (b - a) * t` |
| `radians<T>` | `(const T&: degrees)` | `T` | Degrees as radians |
| `degrees<T>` | `(const T&: radians)` | `T` | Radians as degrees |
| `set_precision` | `(unsigned long int: bits)` | `void` | Sets this thread's `BigFloat` precision in bits, at least 2 (53 to begin with) |
| `precision` | `()` | `unsigned long int` | This thread's `BigFloat` precision in bits |
| `set_digits` | `(unsigned long int: digits)` | `void` | Sets the precision to enough bits for that many decimal digits |
| `digits` | `()` | `unsigned long int` | The precision in decimal digits |
| `operator+` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)`<br>`(const T&: a, const BigComplex&: b)`<br>`(const BigComplex&: a, const T&: b)` | `BigFloat`<br>`BigComplex` | A number plus a `BigFloat` or `BigComplex`, either way round |
| `operator-` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)`<br>`(const T&: a, const BigComplex&: b)`<br>`(const BigComplex&: a, const T&: b)` | `BigFloat`<br>`BigComplex` | A number minus a `BigFloat` or `BigComplex`, either way round |
| `operator*` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)`<br>`(const T&: a, const BigComplex&: b)`<br>`(const BigComplex&: a, const T&: b)` | `BigFloat`<br>`BigComplex` | A number times a `BigFloat` or `BigComplex`, either way round |
| `operator/` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)`<br>`(const T&: a, const BigComplex&: b)`<br>`(const BigComplex&: a, const T&: b)` | `BigFloat`<br>`BigComplex` | A number divided by a `BigFloat` or `BigComplex`, either way round |
| `operator==` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)`<br>`(const T&: a, const BigComplex&: b)`<br>`(const BigComplex&: a, const T&: b)` | `bool` | True when the two are equal |
| `operator!=` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)`<br>`(const T&: a, const BigComplex&: b)`<br>`(const BigComplex&: a, const T&: b)` | `bool` | True when the two differ |
| `operator<` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)` | `bool` | True when this one comes before the other |
| `operator>` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)` | `bool` | True when this one comes after the other |
| `operator<=` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)` | `bool` | True when this one comes before the other or equals it |
| `operator>=` | `(const T&: a, const BigFloat&: b)`<br>`(const BigFloat&: a, const T&: b)` | `bool` | True when this one comes after the other or equals it |

### `std::math::BigFloat` (class)

A float with as many bits as the current precision; every calculation is rounded to it.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `BigFloat(...)` | `()`<br>`(long int: value)`<br>`(float: value)`<br>`(long float: value)`<br>`(long long float: value)`<br>`(long double: value)`<br>`(long long double: value)`<br>`(const string&: digits)` | — | Zero, or a number of any type, or one read from text such as `"1e-45"` |
| `to_string` | `()`<br>`(unsigned long int: digits)` | `string` | The digits as text, or `digits` of them |
| `is_zero` | `()` | `bool` | Whether it's 0 |
| `is_negative` | `()` | `bool` | Whether it's below 0 |
| `is_positive` | `()` | `bool` | Whether it's above 0 |
| `is_integer` | `()` | `bool` | Whether it's a whole number |
| `is_finite` | `()` | `bool` | Whether it isn't infinite or NaN |
| `is_infinite` | `()` | `bool` | Whether it's ±∞ |
| `is_nan` | `()` | `bool` | Whether it's NaN |
| `sign` | `()` | `int` | −1, 0 or 1 |
| `abs` | `()` | `BigFloat` | The absolute value |
| `operator-` | `()`<br>`(const BigFloat&: other)` | `BigFloat` | The negation, or the difference |
| `operator+` | `(const BigFloat&: other)` | `BigFloat` | The sum |
| `operator*` | `(const BigFloat&: other)` | `BigFloat` | The product |
| `operator/` | `(const BigFloat&: other)` | `BigFloat` | The quotient |
| `operator==` | `(const BigFloat&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const BigFloat&: other)` | `bool` | True when the two differ |
| `operator<` | `(const BigFloat&: other)` | `bool` | True when this one comes before the other |
| `operator>` | `(const BigFloat&: other)` | `bool` | True when this one comes after the other |
| `operator<=` | `(const BigFloat&: other)` | `bool` | True when this one comes before the other or equals it |
| `operator>=` | `(const BigFloat&: other)` | `bool` | True when this one comes after the other or equals it |
| `operator+=` | `(const BigFloat&: other)` | `BigFloat&` | `a += b` is `a = a + b` |
| `operator-=` | `(const BigFloat&: other)` | `BigFloat&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const BigFloat&: other)` | `BigFloat&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const BigFloat&: other)` | `BigFloat&` | `a /= b` is `a = a / b` |
| `operator short short float` | `()` | `short short float` | Rounded to a `short short float` |
| `operator short float` | `()` | `short float` | Rounded to a `short float` |
| `operator float` | `()` | `float` | Rounded to a `float` |
| `operator long float` | `()` | `long float` | Rounded to a `long float` |
| `operator long long float` | `()` | `long long float` | Rounded to a `long long float` |
| `operator long double` | `()` | `long double` | Rounded to a `long double` |
| `operator long long double` | `()` | `long long double` | Rounded to a `long long double` |

### `std::math::BigComplex` (class)

A complex number with `BigFloat` parts.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `BigComplex(...)` | `()`<br>`(const BigFloat&: real)`<br>`(const BigFloat&: real, const BigFloat&: imaginary)`<br>`(long int: real)`<br>`(float: real)`<br>`(float: real, float: imaginary)` | — | 0, or a real part and an optional imaginary part |
| `i` (static) | `()` | `BigComplex` | The imaginary unit |
| `polar` (static) | `(const BigFloat&: magnitude, const BigFloat&: angle)` | `BigComplex` | The number with that magnitude and angle |
| `real` | `()` | `BigFloat` | The real part |
| `imaginary` | `()` | `BigFloat` | The imaginary part |
| `magnitude` | `()` | `BigFloat` | The distance from 0 |
| `argument` | `()` | `BigFloat` | The angle, from −π to π |
| `conjugate` | `()` | `BigComplex` | The same number with the imaginary part negated |
| `to_string` | `()`<br>`(unsigned long int: digits)` | `string` | Text such as `1 + 2i` |
| `is_zero` | `()` | `bool` | Whether it's 0 |
| `is_real` | `()` | `bool` | Whether the imaginary part is 0 |
| `is_imaginary` | `()` | `bool` | Whether the real part is 0 |
| `is_finite` | `()` | `bool` | Whether both parts are finite |
| `operator-` | `()`<br>`(const BigComplex&: other)` | `BigComplex` | The negation, or the difference |
| `operator+` | `(const BigComplex&: other)` | `BigComplex` | The sum |
| `operator*` | `(const BigComplex&: other)` | `BigComplex` | The product |
| `operator/` | `(const BigComplex&: other)` | `BigComplex` | The quotient |
| `operator==` | `(const BigComplex&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const BigComplex&: other)` | `bool` | True when the two differ |
| `operator+=` | `(const BigComplex&: other)` | `BigComplex&` | `a += b` is `a = a + b` |
| `operator-=` | `(const BigComplex&: other)` | `BigComplex&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const BigComplex&: other)` | `BigComplex&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const BigComplex&: other)` | `BigComplex&` | `a /= b` is `a = a / b` |

### `std::math::Complex<T>` (class)

A complex number with parts of float type `T`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Complex(...)` | `()`<br>`(const T&: real)`<br>`(const T&: real, const T&: imaginary)` | — | 0, or a real part and an optional imaginary part |
| `i` (static) | `()` | `Complex` | The imaginary unit |
| `polar` (static) | `(const T&: magnitude, const T&: angle)` | `Complex` | The number with that magnitude and angle |
| `real` | `()` | `T` | The real part |
| `imaginary` | `()` | `T` | The imaginary part |
| `magnitude` | `()` | `T` | The distance from 0 |
| `magnitude_squared` | `()` | `T` | The magnitude squared, without a square root |
| `argument` | `()` | `T` | The angle, from −π to π |
| `conjugate` | `()` | `Complex` | The same number with the imaginary part negated |
| `reciprocal` | `()` | `Complex` | 1 / z |
| `to_string` | `()` | `string` | Text such as `1 + 2i` |
| `is_zero` | `()` | `bool` | Whether it's 0 |
| `is_real` | `()` | `bool` | Whether the imaginary part is 0 |
| `is_imaginary` | `()` | `bool` | Whether the real part is 0 |
| `is_finite` | `()` | `bool` | Whether both parts are finite |
| `operator-` | `()`<br>`(const Complex&: other)`<br>`(const T&: other)` | `Complex` | The negation, or the difference |
| `operator+` | `(const Complex&: other)`<br>`(const T&: other)` | `Complex` | The sum |
| `operator*` | `(const Complex&: other)`<br>`(const T&: other)` | `Complex` | The product |
| `operator/` | `(const Complex&: other)`<br>`(const T&: other)` | `Complex` | The quotient |
| `operator==` | `(const Complex&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Complex&: other)` | `bool` | True when the two differ |
| `operator+=` | `(const Complex&: other)` | `Complex&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Complex&: other)` | `Complex&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const Complex&: other)` | `Complex&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const Complex&: other)` | `Complex&` | `a /= b` is `a = a / b` |
