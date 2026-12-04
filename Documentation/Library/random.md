# random

`random` makes random numbers, booleans, characters and strings, and shuffles collections.

```walnut
import module.random
```

Everything in `random` is in the namespace `std::random`. The functions use Fizmo's random number generators: the free functions draw from the operating system's secure random source, and a [`Generator`](#generator) gives a repeatable sequence from a seed.

## Contents

1. [A first example](#a-first-example)
2. [Numbers](#numbers)
3. [Booleans](#booleans)
4. [Characters](#characters)
5. [Strings and text](#strings-and-text)
6. [Shuffling](#shuffling)
7. [Generator](#generator)
8. [While compiling](#while-compiling)
9. [Errors](#errors)

## A first example

```walnut
import module.random
import module.io

using std::random::random_int;
using std::random::random_float;
using std::random::random_bool;
using std::random::random_string;

function main() -> int {
    int: die = random_int(1, 6);
    float: angle = random_float(0.0, 360.0);
    bool: heads = random_bool();
    string: password = random_string(12);
    std::io::println("rolled ", die, ", password ", password);
    return 0;
} end function main
```

## Numbers

| Function | Gives |
|---|---|
| `random_int(lo, hi)` | An integer from `lo` to `hi`, both included. `lo` and `hi` have the same integer type, which is also the result's type |
| `random_int<T>()` | Any value of the integer type `T` |
| `random_float(lo, hi)` | A float between `lo` and `hi`, of the same float type as the bounds |
| `random_float<T>()` | A float of type `T` from `0` up to (but not including) `1` |
| `random_float(lo, hi, decimals)` | A number with at most `decimals` digits after the point, from `lo` to `hi` including both, each possible value equally likely: `random_float(1.0, 9.99, 2u)` gives prices such as `3.61` or `9.99`. `decimals` can be any `unsigned int`. Every value the float type can tell apart counts, so `random_float(0.0, 1.0, 30u)` works with a `double` and the wider float types take even more; once `decimals` is finer than the type can store near the bounds, the result is an ordinary random float rounded to the nearest number with that many decimals. If no such number lies between the bounds, such as `random_float(0.12, 0.125, 2u)`, it's a runtime error |

- Every integer and float width works, from `short short int` to `long long integer` and from `short short float` to `long long double`. Wide types get random bits for their whole width, not just 64 of them.
- The bounds can be given in either order.
- Every value in the range is equally likely.

## Booleans

`random_bool()` is `true` half the time. `random_bool(chance)` is `true` with the given probability, a `short float` from `0.0` (never) to `1.0` (always).

## Characters

| Function | Gives |
|---|---|
| `random_char()` | A letter (`A`-`Z`, `a`-`z`) or a digit (`0`-`9`) |
| `random_char(lo, hi)` | A character from `lo` to `hi`, both included, such as `random_char('a', 'z')`. Any Unicode range works; the surrogate code points `U+D800`-`U+DFFF` are skipped |
| `random_char(alphabet)` | One of the characters of the string `alphabet`, each equally likely |

## Strings and text

| Function | Gives |
|---|---|
| `random_string(length)` | `length` random letters and digits |
| `random_string(length, alphabet)` | `length` characters picked from `alphabet` |
| `random_text(...)` | The same two forms, giving a `text` (the alphabet is a `text` too) |

```walnut
import module.random

function main() -> int {
    string: code = std::random::random_string(6, "0123456789");
    text: greek = std::random::random_text(4, `αβγδ`);
    return 0;
} end function main
```

Here `code` is six digits and `greek` is four Greek letters. Lengths and alphabets count characters, not bytes.

## Shuffling

`shuffle(items)` puts the elements of anything with `size()` and `[]` in a random order, such as a `Vector`, a `DynamicArray` or an array. Every order is equally likely.

```walnut
import module.random
import module.collections

function main() -> int {
    std::collections::Vector<int>: deck{1, 2, 3, 4, 5};
    std::random::shuffle(deck);
    return 0;
} end function main
```

## Generator

A `Generator` has all the functions above as methods, but takes its numbers from a seeded generator (a 64-bit Mersenne Twister) instead of the operating system. Two generators with the same seed give the same sequence, so a game or a simulation can be replayed. Without a seed, a generator starts from a random one.

```walnut
import module.random

using std::random::Generator;

function main() -> int {
    Generator: a(2026ul);
    Generator: b(2026ul);
    bool: same = a.random_int(1, 100) == b.random_int(1, 100);
    a.seed(7ul);
    float: f = a.random_float<float>();
    return 0;
} end function main
```

Here `same` is always `true`.

| Method | Does |
|---|---|
| `Generator()`, `Generator(seed)` | A generator with a random seed, or with the given `unsigned long int` seed |
| `seed(value)` | Starts the sequence over from a new seed |
| `reseed()` | Starts over from a random seed |
| `random_int`, `random_float`, `random_bool`, `random_char`, `random_string`, `random_text`, `shuffle` | The same as the free functions |

A generator is fast, but its numbers are predictable to anyone who knows the seed, so use the free functions for passwords, keys and tokens.

## While compiling

The free functions also work in code that runs while compiling: the initializer of a `constexpr` or `constinit` variable, a `static_assert`, an `if constexpr` condition, and `constexpr` functions called from those. The value is picked once, by the compiler, and built into the program.

```walnut
import module.random

constexpr int: roll = std::random::random_int(1, 6);
constexpr string: build_id = std::random::random_string(16);

constexpr function die() -> int {
    return std::random::random_int(1, 6);
} end function die

constexpr int: first = die();
constexpr int: second = die();

static_assert(roll >= 1 && roll <= 6, "a die roll");
```

- `random_int`, `random_float`, `random_bool`, `random_char`, `random_string` and `random_text` all work, in both forms, for every width.
- The numbers come from ChaCha20, keyed with 256 bits from the operating system's secure random source (the same source the free functions use when the program runs). The key is new every time `walnut` runs, so each build gets new values, and nobody can work them out without that key.
- Each variable, `static_assert` or `if constexpr` gets its own numbers, and so does each call inside it, so `first` and `second` above are separate rolls. A variable keeps its value everywhere it's used in one build: `roll * 10` uses the same `roll`.
- `--random-seed <text>` (or the `WALNUT_RANDOM_SEED` environment variable) keys the generator from that text instead, so every build gets the same values. That is for tests and reproducible builds; a value anyone can rebuild isn't secret.
- A value built into a program is in the program file, so anyone who has the file can read it. Use compile-time values for things that must differ between builds, not for secrets the program's users mustn't see.
- Outside those places, such as `const int: n = random_int(1, 6);` or a call in an ordinary function, the call still happens when the program runs.
- Editors don't show the value of a compile-time random variable, because they ask a separate run of `walnut` that has a different key; the hover says the value is picked while compiling instead. With `--random-seed` they show it.
- `Generator` and `shuffle` only work when the program runs.

## Errors

These stop the program with a runtime error:

- a `random_int` or `random_float` bound that is `inf`, `nan`, `undefined` or `indeterminate`;
- a negative length for `random_string` or `random_text`;
- an empty alphabet, or one that isn't valid UTF-8;
- a `random_char(lo, hi)` range that goes past `U+10FFFF` or holds only surrogates.

## Reference

Every public name in `random`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::random`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `random_int<T>` | `(const T&: lo, const T&: hi)`<br>`()` | `T` | An integer from `lo` to `hi`, both included and in either order, every value equally likely; with no bounds, any value of `T` |
| `random_float<T>` | `(const T&: lo, const T&: hi)`<br>`(const T&: lo, const T&: hi, unsigned int: decimals)`<br>`()` | `T` | A float between `lo` and `hi`; with `decimals`, one with at most that many digits after the point, from `lo` to `hi` including both; with no bounds, from 0 up to but not including 1 |
| `random_bool` | `()`<br>`(short float: probability)` | `bool` | `true` half the time, or with the given probability from 0 (never) to 1 (always) |
| `random_char` | `()`<br>`(char: lo, char: hi)`<br>`(const string&: alphabet)` | `char` | A letter or digit; a character from `lo` to `hi` (skipping the surrogates); or one of the characters of `alphabet` |
| `random_string` | `(unsigned long int: length)`<br>`(unsigned long int: length, const string&: alphabet)` | `string` | `length` random letters and digits, or `length` characters picked from `alphabet` |
| `random_text` | `(unsigned long int: length)`<br>`(unsigned long int: length, const text&: alphabet)` | `text` | The same as `random_string`, giving a `text` |
| `shuffle<C>` | `(C&: items)` | `void` | Puts the elements of anything with `size()` and `[]` in a random order, every order equally likely |

### `std::random::Generator` (class)

A seeded random number generator (a 64-bit Mersenne Twister) with every function above as a method. The same seed gives the same sequence.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Generator(...)` | `()`<br>`(unsigned long int: seed)` | — | A generator starting from a random seed, or from `seed` |
| `seed` | `(unsigned long int: value)` | `void` | Starts the sequence again from `value` |
| `reseed` | `()` | `void` | Starts again from a fresh random seed |
| `random_int<T>` | `(const T&: lo, const T&: hi)`<br>`()` | `T` | Like `std::random::random_int`, from this generator |
| `random_float<T>` | `(const T&: lo, const T&: hi)`<br>`(const T&: lo, const T&: hi, unsigned int: decimals)`<br>`()` | `T` | Like `std::random::random_float`, from this generator |
| `random_bool` | `()`<br>`(short float: probability)` | `bool` | Like `std::random::random_bool`, from this generator |
| `random_char` | `()`<br>`(char: lo, char: hi)`<br>`(const string&: alphabet)` | `char` | Like `std::random::random_char`, from this generator |
| `random_string` | `(unsigned long int: length)`<br>`(unsigned long int: length, const string&: alphabet)` | `string` | Like `std::random::random_string`, from this generator |
| `random_text` | `(unsigned long int: length)`<br>`(unsigned long int: length, const text&: alphabet)` | `text` | Like `std::random::random_text`, from this generator |
| `shuffle<C>` | `(C&: items)` | `void` | Like `std::random::shuffle`, from this generator |
