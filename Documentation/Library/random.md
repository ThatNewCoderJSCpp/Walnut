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
6. [Character sets](#character-sets)
7. [Shuffling](#shuffling)
8. [Generator](#generator)
9. [While compiling](#while-compiling)
10. [Errors](#errors)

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
| `random_float(lo, hi)` | A float from `lo` to `hi`, both included, of the same float type as the bounds |
| `random_float<T>()` | A float of type `T` from `0` to `1`, both included |
| `random_float(lo, hi, decimals)` | A number with at most `decimals` digits after the point, from `lo` to `hi` including both, each possible value equally likely: `random_float(1.0, 9.99, 2u)` gives prices such as `3.61` or `9.99`. `decimals` can be any `unsigned int`. Every value the float type can tell apart counts, so `random_float(0.0, 1.0, 30u)` works with a `double` and the wider float types take even more; once `decimals` is finer than the type can store near the bounds, the result is an ordinary random float rounded to the nearest number with that many decimals. If no such number lies between the bounds, such as `random_float(0.12, 0.125, 2u)`, it's a runtime error |

- Every integer and float width works, from `short short int` to `long long integer` and from `short short float` to `long long double`. Wide types get random bits for their whole width, not just 64 of them.
- The bounds can be given in either order.
- `random_float` picks a point evenly from `lo` to `hi` and rounds it to the nearest value the float type can hold, so every float between the bounds can come up, each as often as its share of the range. The bounds themselves can come up too, but each is only as likely as any one value next to it, so with the wider float types an exact `0` or `1` is very rare.
- Every value in the range is equally likely.

## Booleans

`random_bool()` is `true` half the time. `random_bool(chance)` is `true` with the given probability, a `short float` from `0.0` (never) to `1.0` (always).

## Characters

| Function | Gives |
|---|---|
| `random_char()` | A letter (`A`-`Z`, `a`-`z`) or a digit (`0`-`9`) |
| `random_char(lo, hi)` | A character from `lo` to `hi`, both included, such as `random_char('a', 'z')`. Any Unicode range works; the surrogate code points `U+D800`-`U+DFFF` are skipped |
| `random_char(alphabet)` | One of the characters of the string `alphabet`, each equally likely |
| `random_char(set)` | One of the characters of a [`CharSet`](#character-sets), each equally likely |

## Strings and text

| Function | Gives |
|---|---|
| `random_string(length)` | `length` random letters and digits |
| `random_string(length, alphabet)` | `length` characters picked from `alphabet` |
| `random_string(length, set)` | `length` characters picked from a [`CharSet`](#character-sets), with one from each group the set requires |
| `random_text(...)` | The same three forms, giving a `text` (the alphabet is a `text` too) |

```walnut
import module.random

function main() -> int {
    string: code = std::random::random_string(6, "0123456789");
    text: greek = std::random::random_text(4, `αβγδ`);
    return 0;
} end function main
```

Here `code` is six digits and `greek` is four Greek letters. Lengths and alphabets count characters, not bytes.

## Character sets

A `CharSet` says which characters `random_string`, `random_text` and `random_char` pick from, without writing them out. It starts empty: every group is opt-in, so adding a group to Walnut later never changes what an existing program makes.

```walnut
import module.random

using std::random::CharSet;
using std::random::CharGroup;
using std::random::random_string;

function main() -> int {
    string: id   = random_string(12, CharSet::alphanumeric());
    string: pin  = random_string(6, CharSet().with(CharGroup::digits));
    string: pass = random_string(16, CharSet::password().without_lookalikes().require(CharGroup::digits, CharGroup::symbols));
    string: fun  = random_string(8, CharSet().with(CharGroup::greek_lower, CharGroup::arrows).add("★☆"));
    return 0;
} end function main
```

Every method gives back a new `CharSet`, so they chain, and the original stays as it was.

| Method | Does |
|---|---|
| `with(groups...)` | Turns groups on |
| `without(groups...)` | Turns groups off (and stops requiring them) |
| `require(groups...)` | Turns groups on and makes every string have at least one character from each |
| `add(characters)` | Adds single characters, such as `add("★☆")` |
| `remove(characters)` | Takes characters out, even ones a group turned on |
| `without_lookalikes()` | Takes out characters that are easy to misread: `0 O o 1 l I \|` and the Greek letters that look like Latin ones (`Α Β Ε Ζ Η Ι Κ Μ Ν Ο Ρ Τ Υ Χ ο`) |

The groups:

| `CharGroup` | Characters |
|---|---|
| `lowercase` | `a`-`z` |
| `uppercase` | `A`-`Z` |
| `digits` | `0`-`9` |
| `symbols` | The 32 ASCII symbols: ``!"#$%&'()*+,-./:;<=>?@[\]^_`{\|}~`` |
| `space` | The space character |
| `greek_lower` | `α`-`ω` (24 letters, without the final `ς`) |
| `greek_upper` | `Α`-`Ω` (24 letters) |
| `arrows` | The Unicode Arrows block, `U+2190`-`U+21FF` (112) |
| `math` | The Unicode Mathematical Operators block, `U+2200`-`U+22FF` (256) |
| `currency` | `$ ¢ £ ¤ ¥` and the Currency Symbols block, `U+20A0`-`U+20C0` |
| `box_drawing` | The Unicode Box Drawing block, `U+2500`-`U+257F` (128) |

Ready-made sets, each a static function on `CharSet`: `none()` (empty, the same as `CharSet()`), `letters()`, `alphanumeric()`, `hex()` (digits and `a`-`f`), and `password()` (lowercase, uppercase, digits and symbols). Your own presets are ordinary functions that give back a `CharSet`.

- A character that two groups share, such as `$` in `symbols` and `currency`, is counted once, so it isn't more likely than the others.
- `require` doesn't make the required characters more likely, and it doesn't put them in fixed places: Walnut makes whole strings and keeps the first one that has every required group, so the result is evenly random among all the strings that follow the rules. It's an error if the string is shorter than the number of required groups, or if `remove` or `without_lookalikes` took out every character of a required group.
- The list of characters is built once, when the set is made or changed, so using the same set in a loop doesn't rebuild it.
- To make and hash a password in one step, see `generate_password` in [crypto](crypto.md#passwords).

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
- an empty `CharSet`, a length shorter than the number of groups a `CharSet` requires, or a required group with none of its characters left in the set;
- a `random_char(lo, hi)` range that goes past `U+10FFFF` or holds only surrogates.

## Reference

Every public name in `random`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::random`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `random_int<T>` | `(const T&: lo, const T&: hi)`<br>`()` | `T` | An integer from `lo` to `hi`, both included and in either order, every value equally likely; with no bounds, any value of `T` |
| `random_float<T>` | `(const T&: lo, const T&: hi)`<br>`(const T&: lo, const T&: hi, unsigned int: decimals)`<br>`()` | `T` | A float from `lo` to `hi`, both included; with `decimals`, one with at most that many digits after the point, from `lo` to `hi` including both; with no bounds, from 0 to 1, both included |
| `random_bool` | `()`<br>`(short float: probability)` | `bool` | `true` half the time, or with the given probability from 0 (never) to 1 (always) |
| `random_char` | `()`<br>`(char: lo, char: hi)`<br>`(const string&: alphabet)`<br>`(const CharSet&: set)` | `char` | A letter or digit; a character from `lo` to `hi` (skipping the surrogates); or one of the characters of `alphabet` or `set` |
| `random_string` | `(unsigned long int: length)`<br>`(unsigned long int: length, const string&: alphabet)`<br>`(unsigned long int: length, const CharSet&: set)` | `string` | `length` random letters and digits, or `length` characters picked from `alphabet` or `set` (with one from each group `set` requires) |
| `random_text` | `(unsigned long int: length)`<br>`(unsigned long int: length, const text&: alphabet)`<br>`(unsigned long int: length, const CharSet&: set)` | `text` | The same as `random_string`, giving a `text` |
| `shuffle<C>` | `(C&: items)` | `void` | Puts the elements of anything with `size()` and `[]` in a random order, every order equally likely |

#### `CharGroup` (enum)

`lowercase`, `uppercase`, `digits`, `symbols`, `space`, `greek_lower`, `greek_upper`, `arrows`, `math`, `currency`, `box_drawing`. See [Character sets](#character-sets) for what each holds.

### `std::random::CharSet` (class)

Which characters to pick from. Starts empty; every method gives back a new set.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `CharSet` (constructor) | `()` | | An empty set |
| `none` (static) | `()` | `CharSet` | An empty set |
| `letters` (static) | `()` | `CharSet` | `lowercase` and `uppercase` |
| `alphanumeric` (static) | `()` | `CharSet` | `lowercase`, `uppercase` and `digits` |
| `hex` (static) | `()` | `CharSet` | `digits` and `a`-`f` |
| `password` (static) | `()` | `CharSet` | `lowercase`, `uppercase`, `digits` and `symbols` |
| `with` | `(CharGroup...: groups)` | `CharSet` | These groups turned on |
| `without` | `(CharGroup...: groups)` | `CharSet` | These groups turned off and no longer required |
| `require` | `(CharGroup...: groups)` | `CharSet` | These groups turned on, with at least one character from each in every string |
| `add` | `(const string&: characters)` | `CharSet` | These characters added |
| `remove` | `(const string&: characters)` | `CharSet` | These characters taken out |
| `without_lookalikes` | `()` | `CharSet` | Easily misread characters taken out |
| `has` | `(CharGroup: g)` | `bool` | Whether the group is on |
| `requires_group` | `(CharGroup: g)` | `bool` | Whether the group is required |
| `contains` | `(char: c)` | `bool` | Whether `c` can be picked |
| `size` | `()` | `unsigned long int` | How many different characters can be picked |
| `empty` | `()` | `bool` | Whether no character can be picked |
| `characters` | `()` | `string` | Every character that can be picked, each once |
| `required_mask` | `()` | `unsigned long int` | The required groups as bits, bit `n` for the group with value `n` |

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
| `random_char` | `()`<br>`(char: lo, char: hi)`<br>`(const string&: alphabet)`<br>`(const CharSet&: set)` | `char` | Like `std::random::random_char`, from this generator |
| `random_string` | `(unsigned long int: length)`<br>`(unsigned long int: length, const string&: alphabet)`<br>`(unsigned long int: length, const CharSet&: set)` | `string` | Like `std::random::random_string`, from this generator |
| `random_text` | `(unsigned long int: length)`<br>`(unsigned long int: length, const text&: alphabet)`<br>`(unsigned long int: length, const CharSet&: set)` | `text` | Like `std::random::random_text`, from this generator |
| `shuffle<C>` | `(C&: items)` | `void` | Like `std::random::shuffle`, from this generator |
