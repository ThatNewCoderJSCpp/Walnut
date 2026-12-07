# symbolic

`symbolic` does exact algebra on expressions such as `x ** 2 * sin(x) + 1/3`: building them, simplifying, differentiating, substituting, turning them into MathText, and evaluating them in any float type or `BigFloat`.

```walnut
import module.symbolic
```

Everything in `symbolic` is in the namespace `std::symbolic`. It uses [math](math.md), so importing `symbolic` also makes `std::math` available. It is built on Fizmo's computer algebra system.

## Contents

1. [Expressions](#expressions)
2. [Making expressions](#making-expressions)
3. [Exact numbers](#exact-numbers)
4. [Operators](#operators)
5. [Functions](#functions)
6. [Simplifying, differentiating and substituting](#simplifying-differentiating-and-substituting)
7. [Questions about an expression](#questions-about-an-expression)
8. [Printing and MathText](#printing-and-mathtext)
9. [Evaluating](#evaluating)
10. [Errors](#errors)
11. [Differences from C++](#differences-from-c)

## Expressions

An `Expression` is a formula made of numbers, symbols, `pi`, `e`, operators and functions:

```walnut
import module.symbolic
import module.io

using Expression = std::symbolic::Expression;

function main() -> int {
    const Expression: x = std::symbolic::symbol("x");
    const Expression: f = x ** 2 * std::symbolic::sin(x) + 3 * x - std::symbolic::rational(5, 2);
    std::io::println(f.derivative("x").simplify().to_string());
    std::io::println(f.to_mathtext_infix());
    std::io::println(f.evaluate<float>("x", 0.5));
    return 0;
} end function main
```

This prints the derivative `2 * x * sin(x) + x^2 * cos(x) + 3`, then `x^2 * sin(x) + 3 * x - 5/2`, then `-0.8801436153489492499316780161961071`.

Expressions are values: copying one is cheap, and methods such as `simplify` give a new expression instead of changing the old one. Equal expressions share their storage, so building the same formula twice costs almost nothing.

## Making expressions

| Function | Gives |
|---|---|
| `symbol(name)` | The symbol `name`, such as `symbol("x")` |
| `number(value)` | A number from any integer or float type, or from a `std::math::BigFloat` |
| `number(digits)` | An exact number from a string: `"42"`, `"0.1"`, `"-2.5e-3"` or `"1/3"` |
| `rational(numerator, denominator)` | The exact fraction `numerator / denominator` |
| `pi()`, `e()` | The constants π and e, kept as symbols, not rounded |
| `positive_infinity()` | ∞ |
| `Expression()` | An empty, invalid expression (see [is_valid](#questions-about-an-expression)) |

`symbol` is not called `variable` because `variable` is a keyword in Walnut, and `positive_infinity` is not called `infinity` for the same reason.

## Exact numbers

Numbers in an expression are exact fractions with no size limit, so `1/3` stays `1/3` and `0.1 + 0.2 - 0.3` simplifies to exactly `0`. Nothing is rounded until you [evaluate](#evaluating).

A float passed to `number`, or used in a mixed operator such as `x * 0.1`, becomes the shortest fraction that rounds back to it, so `number(0.1)` is `1/10`, not the binary value nearest to 0.1. A `BigFloat` is converted exactly. To be sure of the value, pass a string: `number("0.1")`.

`pi()` and `e()` are symbols, so `sin(pi() / 6)` simplifies to `1/2` and `ln(e())` to `1`.

## Operators

`+`, `-`, `*`, `/`, `**` (power) and `%` (remainder) work between expressions, and `+`, `-`, `*`, `/` and `**` also between an expression and any integer or float, on either side: `3 * x`, `x / 2`, `2 ** x`. `+=`, `-=`, `*=` and `/=` work with another expression. Unary `-` negates.

The operators build the formula without simplifying it. Call `simplify` or `full_simplify` when you want it tidied.

`==` and `!=` compare symbolically: `a == b` is true when `a - b` simplifies to `0`, so `(x + 1) ** 2 == x ** 2 + 2 * x + 1` is true. `identical` checks whether two expressions are written the same way.

## Functions

Every function takes and gives an `Expression`.

| Functions | |
|---|---|
| `sqrt`, `cbrt`, `root(x, n)`, `pow(base, exponent)`, `exp` | Powers and roots |
| `ln`, `log(x, base)`, `log2`, `log10` | Logarithms |
| `sin`, `cos`, `tan`, `sec`, `csc`, `cot` | Trigonometry |
| `arcsin`, `arccos`, `arctan`, `arcsec`, `arccsc`, `arccot` | Inverse trigonometry; `asin`, `acos`, `atan`, `asec`, `acsc` and `acot` are other names for them |
| `sinh`, `cosh`, `tanh`, `sech`, `csch`, `coth`, `arcsinh`, `arccosh`, `arctanh`, `arcsech`, `arccsch`, `arccoth` | Hyperbolic functions; `asinh`, `acosh`, `atanh`, `asech`, `acsch` and `acoth` are other names for the inverses |
| `abs`, `sign`, `floor`, `ceiling`, `round`, `trunc`, `fractional_part`, `unit_step` | Pieces of numbers |
| `factorial`, `gamma`, `beta(a, b)`, `digamma`, `trigamma`, `polygamma(n, x)`, `combination(n, k)`, `permutation(n, k)` | Factorials and gamma |
| `erf`, `erfc`, `erfi`, `inv_erf`, `inv_erfc`, `inv_erfi` | Error functions |
| `exp_integral`, `log_integral`, `sin_integral`, `cos_integral`, `sinh_integral`, `cosh_integral`, `fresnel_s`, `fresnel_c` | Integral functions |
| `riemann_zeta`, `dilogarithm`, `trilogarithm`, `polylog(s, x)`, `lambert_w(x)`, `lambert_w(x, branch)` | Zeta, polylogarithms and Lambert W |
| `sinc`, `normalized_sinc`, `gudermannian`, `inv_gudermannian` | Others |

## Simplifying, differentiating and substituting

| Method | Gives |
|---|---|
| `simplify()` | The expression with numbers folded and like terms combined |
| `full_simplify()` | A stronger, slower simplification that also uses identities |
| `derivative(name)` | The derivative with respect to the symbol `name` |
| `derivative(name, order)` | The `order`th derivative; order `0` gives the expression back |
| `substitute(name, replacement)` | The expression with the symbol `name` replaced by another expression or by a number |

Antiderivatives and definite integrals are in [integration](integration.md).

## Questions about an expression

| Method | |
|---|---|
| `is_valid()` | False only for an empty `Expression()` |
| `is_number()`, `is_integer()` | Whether it is an exact number, or an exact whole number |
| `is_variable()` | Whether it is a single symbol |
| `is_constant()` | Whether it has no symbols, such as `pi() / 2` |
| `is_zero()` | Whether it simplifies to `0` |
| `depends_on(name)` | Whether the symbol `name` appears in it |
| `variable_count()`, `variable_name(index)` | The symbols it uses |
| `numerator()`, `denominator()` | The parts of an exact number, as strings of digits, since they can be any size |

## Printing and MathText

`to_string()` gives a readable form such as `x^2 * sin(x) + 3 * x - 5/2`, and `to_text()` gives the same as a `text`.

`to_mathtext()` gives the expression in MathText's brace form, which Fizmo's MathText renderer draws as typeset math:

```
subtract{add{multiply{power{"x", 2}, sin{"x"}}, multiply{3, "x"}}, fraction{5, 2}}
```

`to_mathtext_infix()` gives the same thing in MathText's ordinary infix form, `x^2 * sin(x) + 3 * x - 5/2`. Both parse with no errors in MathText, so they can be stored, edited or drawn.

## Evaluating

`evaluate<T>` works out the value of an expression in the type `T`, which can be any float type from `short short float` to `long long double`, or `std::math::BigFloat`:

| Method | |
|---|---|
| `evaluate<T>()` | The value of an expression with no symbols |
| `evaluate<T>(name, value)` | The value with the one symbol `name` set to `value` |
| `evaluate<T>(values)` | The value with symbols set from a `Values<T>` |

`Values<T>` holds a value for each symbol:

```walnut
std::symbolic::Values<float>: values;
values.set("x", 2.0);
values.set("y", 3.0);
const float: v = (x * y + y ** 2).evaluate<float>(values);
```

`set(name, value)`, `has(name)`, `clear()` and `size()` work as their names say.

The exact parts are rounded only at the end, in `T`, so a `BigFloat` evaluation gives every digit of the current [precision](math.md#precision) and a `long double` one every digit a `long double` holds.

## Errors

The class `std::errors::symbolic_error` is thrown, with a message from `what()`, when:

- an expression is evaluated with a symbol that has no value, or an empty expression is evaluated,
- `numerator` or `denominator` is used on something that is not an exact number,
- `derivative` is given a negative order,
- `variable_name` is given an index out of range,
- `symbol` is given an empty name, or `rational` a denominator of `0`.

A string passed to `number` that is not an exact number stops the program with a runtime error.

## Differences from C++

- C++ has no computer algebra in its standard library.
- Numbers are exact fractions, and `pi` and `e` are symbols, instead of being rounded to `double`.
- `**` is the power operator, and `==` compares mathematically rather than by how the expression is written.

## Reference

Every public name in `symbolic`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::symbolic_error` (class)

Thrown for text that isn't a number, an expression that can't be evaluated, or a symbol left without a value.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `symbolic_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::symbolic`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `Real<T>` (concept) | | `bool` | True for the built-in float types and `BigFloat`, which `evaluate` can give |
| `Scalar<T>` (concept) | | `bool` | True for the number types that mix with expressions in arithmetic |
| `symbol` | `(const string&: name)` | `Expression` | The symbol `name`, such as `symbol("x")` |
| `number<T>` | `(const T&: value)`<br>`(const std::math::BigFloat&: value)`<br>`(const string&: digits)` | `Expression` | A number from any integer or float type or a `BigFloat`, or an exact number from text such as `"0.1"` or `"1/3"` |
| `rational` | `(long int: numerator, unsigned long int: denominator)` | `Expression` | The exact fraction `numerator / denominator` |
| `pi` | `()` | `Expression` | π, kept as a symbol rather than rounded |
| `e` | `()` | `Expression` | e, kept as a symbol rather than rounded |
| `positive_infinity` | `()` | `Expression` | ∞ |
| `operator+` | `(const Expression&: a, const T&: b)`<br>`(const T&: a, const Expression&: b)` | `Expression` | An expression plus a number, either way round |
| `operator-` | `(const Expression&: a, const T&: b)`<br>`(const T&: a, const Expression&: b)` | `Expression` | An expression minus a number, either way round |
| `operator*` | `(const Expression&: a, const T&: b)`<br>`(const T&: a, const Expression&: b)` | `Expression` | An expression times a number, either way round |
| `operator/` | `(const Expression&: a, const T&: b)`<br>`(const T&: a, const Expression&: b)` | `Expression` | An expression divided by a number, either way round |
| `operator**` | `(const Expression&: a, const T&: b)`<br>`(const T&: a, const Expression&: b)` | `Expression` | An expression to a number's power, or a number to an expression's power |
| `pow` | `(const Expression&: base, const Expression&: exponent)` | `Expression` | `base` to the power `exponent` |
| `root` | `(const Expression&: x, const Expression&: n)` | `Expression` | The `n`th root |
| `log` | `(const Expression&: x, const Expression&: base)` | `Expression` | The log of `x` in base `base` |
| `log2` | `(const Expression&: x)` | `Expression` | The base-2 log |
| `log10` | `(const Expression&: x)` | `Expression` | The base-10 log |
| `beta` | `(const Expression&: a, const Expression&: b)` | `Expression` | The beta function B(a, b) |
| `polygamma` | `(const Expression&: n, const Expression&: x)` | `Expression` | The `n`th derivative of digamma |
| `lambert_w` | `(const Expression&: x)`<br>`(const Expression&: x, long int: branch)` | `Expression` | The Lambert W function, on the principal branch or `branch` |
| `polylog` | `(const Expression&: s, const Expression&: x)` | `Expression` | The polylogarithm Liₛ(x) |
| `combination` | `(const Expression&: n, const Expression&: k)` | `Expression` | n choose k |
| `permutation` | `(const Expression&: n, const Expression&: k)` | `Expression` | The number of ordered picks of k from n |
| `abs` | `(const Expression&: x)` | `Expression` | The absolute value |
| `floor` | `(const Expression&: x)` | `Expression` | Rounded down |
| `ceiling` | `(const Expression&: x)` | `Expression` | Rounded up |
| `round` | `(const Expression&: x)` | `Expression` | Rounded to the nearest whole number |
| `trunc` | `(const Expression&: x)` | `Expression` | Rounded toward zero |
| `fractional_part` | `(const Expression&: x)` | `Expression` | x minus its floor |
| `sign` | `(const Expression&: x)` | `Expression` | −1, 0 or 1 |
| `unit_step` | `(const Expression&: x)` | `Expression` | The Heaviside step: 0 below zero, 1 from zero on |
| `sqrt` | `(const Expression&: x)` | `Expression` | √x |
| `cbrt` | `(const Expression&: x)` | `Expression` | The cube root |
| `exp` | `(const Expression&: x)` | `Expression` | eˣ |
| `ln` | `(const Expression&: x)` | `Expression` | The natural log |
| `sin` | `(const Expression&: x)` | `Expression` | Sine |
| `cos` | `(const Expression&: x)` | `Expression` | Cosine |
| `tan` | `(const Expression&: x)` | `Expression` | Tangent |
| `csc` | `(const Expression&: x)` | `Expression` | Cosecant |
| `sec` | `(const Expression&: x)` | `Expression` | Secant |
| `cot` | `(const Expression&: x)` | `Expression` | Cotangent |
| `arcsin` | `(const Expression&: x)` | `Expression` | Inverse sine |
| `arccos` | `(const Expression&: x)` | `Expression` | Inverse cosine |
| `arctan` | `(const Expression&: x)` | `Expression` | Inverse tangent |
| `arccsc` | `(const Expression&: x)` | `Expression` | Inverse cosecant |
| `arcsec` | `(const Expression&: x)` | `Expression` | Inverse secant |
| `arccot` | `(const Expression&: x)` | `Expression` | Inverse cotangent |
| `sinh` | `(const Expression&: x)` | `Expression` | Hyperbolic sine |
| `cosh` | `(const Expression&: x)` | `Expression` | Hyperbolic cosine |
| `tanh` | `(const Expression&: x)` | `Expression` | Hyperbolic tangent |
| `csch` | `(const Expression&: x)` | `Expression` | Hyperbolic cosecant |
| `sech` | `(const Expression&: x)` | `Expression` | Hyperbolic secant |
| `coth` | `(const Expression&: x)` | `Expression` | Hyperbolic cotangent |
| `arcsinh` | `(const Expression&: x)` | `Expression` | Inverse hyperbolic sine |
| `arccosh` | `(const Expression&: x)` | `Expression` | Inverse hyperbolic cosine |
| `arctanh` | `(const Expression&: x)` | `Expression` | Inverse hyperbolic tangent |
| `arccsch` | `(const Expression&: x)` | `Expression` | Inverse hyperbolic cosecant |
| `arcsech` | `(const Expression&: x)` | `Expression` | Inverse hyperbolic secant |
| `arccoth` | `(const Expression&: x)` | `Expression` | Inverse hyperbolic cotangent |
| `asin` | `(const Expression&: x)` | `Expression` | The same as `arcsin` |
| `acos` | `(const Expression&: x)` | `Expression` | The same as `arccos` |
| `atan` | `(const Expression&: x)` | `Expression` | The same as `arctan` |
| `acsc` | `(const Expression&: x)` | `Expression` | The same as `arccsc` |
| `asec` | `(const Expression&: x)` | `Expression` | The same as `arcsec` |
| `acot` | `(const Expression&: x)` | `Expression` | The same as `arccot` |
| `asinh` | `(const Expression&: x)` | `Expression` | The same as `arcsinh` |
| `acosh` | `(const Expression&: x)` | `Expression` | The same as `arccosh` |
| `atanh` | `(const Expression&: x)` | `Expression` | The same as `arctanh` |
| `acsch` | `(const Expression&: x)` | `Expression` | The same as `arccsch` |
| `asech` | `(const Expression&: x)` | `Expression` | The same as `arcsech` |
| `acoth` | `(const Expression&: x)` | `Expression` | The same as `arccoth` |
| `sinc` | `(const Expression&: x)` | `Expression` | sin(x) / x |
| `normalized_sinc` | `(const Expression&: x)` | `Expression` | sin(πx) / (πx) |
| `erf` | `(const Expression&: x)` | `Expression` | The error function |
| `erfc` | `(const Expression&: x)` | `Expression` | The complementary error function, 1 − erf |
| `erfi` | `(const Expression&: x)` | `Expression` | The imaginary error function |
| `inv_erf` | `(const Expression&: x)` | `Expression` | The inverse error function |
| `inv_erfc` | `(const Expression&: x)` | `Expression` | The inverse of erfc |
| `inv_erfi` | `(const Expression&: x)` | `Expression` | The inverse of erfi |
| `gamma` | `(const Expression&: x)` | `Expression` | The gamma function Γ |
| `factorial` | `(const Expression&: x)` | `Expression` | x!, which is Γ(x + 1) |
| `digamma` | `(const Expression&: x)` | `Expression` | ψ, the derivative of ln Γ |
| `trigamma` | `(const Expression&: x)` | `Expression` | ψ′, the derivative of digamma |
| `riemann_zeta` | `(const Expression&: x)` | `Expression` | The Riemann zeta function ζ |
| `dilogarithm` | `(const Expression&: x)` | `Expression` | Li₂ |
| `trilogarithm` | `(const Expression&: x)` | `Expression` | Li₃ |
| `exp_integral` | `(const Expression&: x)` | `Expression` | The exponential integral Ei |
| `log_integral` | `(const Expression&: x)` | `Expression` | The logarithmic integral li |
| `sin_integral` | `(const Expression&: x)` | `Expression` | The sine integral Si |
| `cos_integral` | `(const Expression&: x)` | `Expression` | The cosine integral Ci |
| `sinh_integral` | `(const Expression&: x)` | `Expression` | The hyperbolic sine integral Shi |
| `cosh_integral` | `(const Expression&: x)` | `Expression` | The hyperbolic cosine integral Chi |
| `fresnel_s` | `(const Expression&: x)` | `Expression` | The Fresnel integral S |
| `fresnel_c` | `(const Expression&: x)` | `Expression` | The Fresnel integral C |
| `gudermannian` | `(const Expression&: x)` | `Expression` | The Gudermannian function |
| `inv_gudermannian` | `(const Expression&: x)` | `Expression` | The inverse Gudermannian function |

### `std::symbolic::Values<T>` (class)

A value for each symbol, for `evaluate`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Values(...)` | `()` | — | No values |
| `set` | `(const string&: name, const T&: value)` | `void` | Gives the symbol `name` a value |
| `has` | `(const string&: name)` | `bool` | Whether `name` has a value |
| `clear` | `()` | `void` | Forgets every value |
| `size` | `()` | `unsigned long int` | How many symbols have values |

### `std::symbolic::Expression` (class)

A symbolic math expression that can be simplified, differentiated, substituted into and evaluated.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Expression(...)` | `()`<br>`(const detail::Node&: n)` | — | An empty, invalid expression |
| `node` | `()` | `const detail::Node&` | The expression's internal tree, for the library's own use |
| `is_valid` | `()` | `bool` | False only for an empty `Expression()` |
| `is_number` | `()` | `bool` | Whether it's an exact number |
| `is_integer` | `()` | `bool` | Whether it's an exact whole number |
| `is_variable` | `()` | `bool` | Whether it's a single symbol |
| `is_constant` | `()` | `bool` | Whether it has no symbols, such as `pi() / 2` |
| `is_zero` | `()` | `bool` | Whether it simplifies to 0 |
| `identical` | `(const Expression&: other)` | `bool` | Whether two expressions are written the same way (`==` checks whether they're equal after simplifying) |
| `depends_on` | `(const string&: name)` | `bool` | Whether the symbol `name` appears in it |
| `variable_count` | `()` | `unsigned long int` | How many different symbols it uses |
| `variable_name` | `(unsigned long int: index)` | `string` | The name of symbol `index` |
| `numerator` | `()` | `string` | An exact number's numerator, as digits |
| `denominator` | `()` | `string` | An exact number's denominator, as digits |
| `to_string` | `()` | `string` | A readable form such as `x^2 * sin(x) + 3 * x - 5/2` |
| `to_text` | `()` | `text` | The same as `to_string()`, as a `text` |
| `to_mathtext` | `()` | `string` | The expression in MathText's brace form, for typesetting |
| `to_mathtext_infix` | `()` | `string` | The expression in MathText's infix form |
| `simplify` | `()` | `Expression` | Numbers folded and like terms combined |
| `full_simplify` | `()` | `Expression` | A stronger, slower simplification that also uses identities |
| `derivative` | `(const string&: name)`<br>`(const string&: name, unsigned long int: order)` | `Expression` | The derivative with respect to `name`, or the `order`th one |
| `substitute` | `(const string&: name, const Expression&: replacement)`<br>`(const string&: name, const T&: value)` | `Expression` | The symbol `name` replaced by another expression or a number |
| `evaluate<T>` | `(const Values<T>&: values)`<br>`()`<br>`(const string&: name, const T&: value)` | `T` | The value in `T`: of an expression with no symbols, with one symbol set, or with symbols from a `Values<T>` |
| `operator-` | `()`<br>`(const Expression&: o)` | `Expression` | The negation, or the difference |
| `operator+` | `(const Expression&: o)` | `Expression` | The sum |
| `operator*` | `(const Expression&: o)` | `Expression` | The product |
| `operator/` | `(const Expression&: o)` | `Expression` | The quotient |
| `operator**` | `(const Expression&: o)` | `Expression` | This to the power `o` |
| `operator%` | `(const Expression&: o)` | `Expression` | The remainder after dividing by `o` |
| `operator+=` | `(const Expression&: o)` | `Expression&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Expression&: o)` | `Expression&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const Expression&: o)` | `Expression&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const Expression&: o)` | `Expression&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Expression&: o)` | `bool` | True when the difference simplifies to 0 |
| `operator!=` | `(const Expression&: o)` | `bool` | True when the difference doesn't simplify to 0 |
