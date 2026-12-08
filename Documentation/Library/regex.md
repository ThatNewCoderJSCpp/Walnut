# regex

`regex` finds and checks text. Two classes do almost everything:

- [`CharSet`](#charset) is a set of characters, such as "letters and digits" or "anything but spaces". Use it when only *which* characters matter: checking a name, filtering a text box, splitting at commas or spaces, trimming. No regex needed.
- [`Regex`](#regex) is characters *in an order*: a date, a price, an email address. Build one from readable steps, `Regex::digit().times(4).and_then("-")`, or from classic regex text, `Regex("\\d{4}-")`. Either way it's the same object with the same methods.

```walnut
import module.regex
```

Everything is in the namespace `std::regex`. It all comes from Fizmo's regex engine, which understands UTF-8: a character is a character however many bytes it takes, letters in every script count as letters, and positions count characters, like the rest of Walnut's strings. Any `Regex` can tell you what it does in plain English with `explain()`.

## Contents

1. [A first example](#a-first-example)
2. [Which one to use](#which-one-to-use)
3. [CharSet](#charset)
4. [Building a Regex](#building-a-regex)
5. [Classic regex text](#classic-regex-text)
6. [Using a Regex](#using-a-regex)
7. [Match](#match)
8. [Flags](#flags)
9. [Pattern](#pattern)
10. [Shortcuts](#shortcuts)

## A first example

```walnut
import module.regex
import module.io

using std::regex::Regex;
using std::regex::CharSet;

function main() -> int {
    Regex: date = Regex::digit().times(4).capture("year")
        .and_then("-")
        .and_then(Regex::digit().times(2).capture("month"));

    std::regex::Match: m = date.find("Due 2026-10, paid");
    if (m) then {
        std::io::println("year ", m.named("year"), " at ", m.start());
    }
    std::io::println(date.replace_all("2026-10", "$<month>/$<year>"));
    std::io::println(date.pattern());

    CharSet: amount = CharSet::digits().allow(".");
    std::io::println(amount.accepts("3.14"), " ", amount.accepts("3,14"));
    std::io::println(CharSet::spaces().united(CharSet::of(",")).split("red, green  blue").size());
    return 0;
} end function main
```

This prints `year 2026 at 4`, `10/2026`, `(?<year>\d{4})-(?<month>\d{2})`, `1 0` and `3`.

## Which one to use

| You want to... | Use |
|---|---|
| allow or block kinds of characters (a text box that takes only numbers) | `CharSet` and `accepts`, `filter`, `first_rejected` |
| split at, trim, count, remove or replace certain characters | `CharSet` and `split`, `trim`, `count_in`, `remove_from`, `replace_in` |
| find or check something with an order or a shape (a date, `#ff8800`, `key = value`) | `Regex`, built from steps |
| paste in a regex you already have | `Regex("...")` |

## CharSet

A `CharSet` is a set of characters. Start from a ready-made set, `everything()` or `nothing()`, then allow or disable kinds of characters; later rules win over earlier ones. The `allow_` and `disable_` methods change the set and give it back, so they chain.

```walnut
CharSet: amount = CharSet::everything().disable_letters().disable_special().disable_spaces();
amount.accepts("3.14");          // true: disable_special() keeps . for decimals
amount.accepts("3,14");          // false
amount.filter("a1b.2 c!");       // "1.2"
amount.describe();               // any character except: letters; punctuation and symbols other than '.'; spaces, tabs and line breaks

CharSet: name = CharSet::nothing().allow_letters().allow(" '-");
name.accepts("Anne-Marie O'Neil");   // true

CharSet: consonants = CharSet::letters().without(CharSet::of("aeiouAEIOU"));
```

| Starting points | |
|---|---|
| `everything()`, `nothing()`, `of("abc")`, `between('a', 'f')` | |
| `digits()`, `numbers()`, `letters()`, `uppercase()`, `lowercase()`, `spaces()`, `punctuation()`, `symbols()`, `special_characters()`, `emoji()`, `hex_digits()`, `word_characters()`, `ascii()` | ready-made sets |

| Changing it | |
|---|---|
| `allow_X()`, `disable_X()` for `digits`, `numbers`, `letters`, `uppercase`, `lowercase`, `spaces`, `newlines`, `punctuation`, `symbols`, `special`, `emoji`, `control` | add or take away a kind |
| `disable_special()` | punctuation and symbols, but keeps `.` so decimals still work |
| `disable_special_except(keep)`, `disable_punctuation_except(keep)`, `disable_symbols_except(keep)` | the same, keeping exactly the characters in `keep` (`""` keeps none) |
| `allow(chars)`, `disable(chars)`, `allow_char(c)`, `disable_char(c)`, `allow_range(a, b)`, `disable_range(a, b)`, `allow_set(other)`, `disable_set(other)` | specific characters, ranges and other sets |
| `only_ascii()`, `allow_hex_digits()` | |

| New sets from two | |
|---|---|
| `a.united(b)` | characters in either |
| `a.without(b)` | characters in `a` but not `b` |
| `a.common(b)` | characters in both |
| `a.inverted()` | everything `a` doesn't contain |

| Checking text | |
|---|---|
| `contains(c)` | whether one character is in the set |
| `accepts(text)` | whether every character of `text` is |
| `any_in(text)` | whether at least one is |
| `first_rejected(text)` | where the first character that isn't in the set is, or `-1` |
| `first_in(text)`, `last_in(text)` | where the first or last character that is in the set is, or `-1` |
| `count_in(text)` | how many characters of `text` are in the set |

| Changing text | |
|---|---|
| `filter(text)` | `text` with only the set's characters kept |
| `remove_from(text)` | `text` with the set's characters taken out |
| `replace_in(text, with)` | each of the set's characters replaced by `with` |
| `trim(text)`, `trim_start(text)`, `trim_end(text)` | the set's characters taken off the ends |
| `split(text)` | the pieces between runs of the set's characters, as a `Vector<string>`, without empty pieces |

| Describing it | |
|---|---|
| `describe()`, `to_regex()` | what it is, in English and as a regex class |

The kinds: **digits** are decimal digits in any script; **numbers** also include `½`, `²` and Roman numerals; **spaces** are all whitespace, including line breaks; **special** is punctuation and symbols together; **emoji** are pictographs and flags (not `#`, `*` or digits).

## Building a Regex

Start from one of `Regex`'s pieces and add steps. Every step gives a new `Regex`, so they chain, and nothing has to be escaped: `Regex::literal("$")` matches a dollar sign. `pattern()` shows the classic regex it builds, which is a good way to learn the syntax.

```walnut
Regex: code = Regex::any_of(CharSet::uppercase()).times(3)
    .and_then("-")
    .and_then(Regex::digit().times(4))
    .whole_text();
code.pattern();              // \A\p{Lu}{3}-\d{4}\z
code.matches("ABC-1234");    // true

Regex: price = Regex::literal("$")
    .and_then(Regex::digits(1).capture("dollars"))
    .and_then(Regex::literal(".").and_then(Regex::digit().times(2)).optional());
price.find("cost: $25.99").named("dollars");   // "25"
```

| Pieces | One of... |
|---|---|
| `literal("text")` | that text, exactly |
| `any_of(set)`, `any_of("abc")` | one character from a [`CharSet`](#charset) or from a list |
| `none_of(set)`, `none_of("abc")` | one character that isn't |
| `digit()`, `letter()`, `space()`, `word_char()` | one digit, letter, whitespace character, or letter/digit/`_` |
| `any_char()`, `any_but_newline()` | any one character, with or without line breaks |
| `text_start()`, `text_end()`, `line_start()`, `line_end()`, `word_edge()` | a place rather than a character |
| `either(a, b)` | `a` or `b` |
| `same_as("name")`, `same_as(n)` | the same text a group matched |
| `digits(n)`, `integer_number()`, `unsigned_integer()`, `decimal_number()`, `identifier()`, `hex_number()`, `hex_color()`, `email()`, `word()` | ready-made |

| Steps | |
|---|---|
| `a.and_then(b)` | `a` followed by `b`. `b` can be a `Regex`, a string (exact text) or a `CharSet` (one of its characters) |
| `a.or_else(b)` | `a` or `b`, with the same three kinds of `b` |
| `optional()`, `one_or_more()`, `zero_or_more()` | repeating |
| `times(n)`, `times(min, max)`, `at_least(n)`, `at_most(n)` | counted |
| `as_few_as_possible()`, `no_backtracking()` | how a repeat behaves |
| `capture()`, `capture("name")`, `group()` | a numbered group, a named group, or a group that doesn't capture |
| `followed_by(b)`, `not_followed_by(b)`, `preceded_by(b)`, `not_preceded_by(b)` | looking around without taking any text |
| `whole_text()` | the entire text has to match |
| `ignore_case()`, `multiline()`, `dot_all()`, `extended()`, `unicode_classes()`, `with_flags(f)` | [flags](#flags) |

A steps-built `Regex` and a classic one mix freely: `Regex("[a-f]+").and_then(Regex::digit())` works.

## Classic regex text

`Regex(pattern)` or `Regex(pattern, flags)` takes a regular expression like `\d{4}-\d{2}`. A pattern that doesn't make sense doesn't throw: `ok()` is `false`, `error()` says what's wrong (`"this ( is never closed"`) and `error_position()` says where. A `Regex` built from steps is always `ok()`.

### Syntax

Inside a Walnut string, a backslash is written `\\`, so `\d` is `"\\d"`.

| Write | Matches |
|---|---|
| `abc` | that text |
| `.` | any character except a line break |
| `[abc]`, `[a-z]`, `[^abc]` | one of those, one in that range, anything but those |
| `[\p{L}--[aeiou]]`, `[a-z&&[^aeiou]]` | letters except vowels: `--` takes away, `&&` keeps what's in both |
| `[[:alpha:]]`, `[[:digit:]]`, ... | POSIX classes |
| `\d`, `\w`, `\s` | a digit, a letter/digit/underscore, whitespace; `\D`, `\W`, `\S` are the opposite |
| `\p{L}`, `\p{Lu}`, `\p{N}`, `\p{P}`, `\p{S}`, `\p{Emoji}`, `\p{ASCII}`, ... | a Unicode category; `\P{...}` is the opposite |
| `\t`, `\n`, `\x41`, `é`, `\u{1F600}` | a tab, a line feed, characters by number |
| `^`, `$` | the start and end of the text (or of a line, with `m`) |
| `\A`, `\z` | the start and end of the text, always |
| `\b`, `\B` | a word boundary, and not one |
| `x*`, `x+`, `x?` | zero or more, one or more, zero or one |
| `x{3}`, `x{2,5}`, `x{2,}` | counted |
| `x*?`, `x+?` | as few as possible |
| `x*+`, `x++` | as many as possible, never giving any back |
| `a\|b` | either |
| `(x)`, `(?<name>x)`, `(?:x)` | a numbered group, a named group, a group that doesn't capture |
| `(?=x)`, `(?!x)`, `(?<=x)`, `(?<!x)` | followed by, not followed by, preceded by, not preceded by |
| `(?>x)` | tried one way only |
| `\1`, `\k<name>` | the same text a group matched |

## Using a Regex

| Method | Gives |
|---|---|
| `matches(text)` | `true` if the whole text fits |
| `contains(text)` | `true` if it fits anywhere |
| `find(text)` | the first [`Match`](#match) |
| `find_from(text, start)` | the first match at or after `start` |
| `find_at(text, position)` | a match that starts exactly at `position` |
| `find_all(text)` | every match as a `Vector<Match>` |
| `match_whole(text)` | the `Match` of the whole text, with its groups |
| `count(text)` | how many matches |
| `replace_all(text, with)`, `replace_first(text, with)`, `replace_count(text, with, limit)` | `with` can use `$1`, `$<name>`, `$&` (the whole match), `` $` `` and `$'` (the text before and after) and `$$` |
| `split(text)` | the pieces between matches, as a `Vector<string>`; captured groups are kept between them |
| `explain()` | the pattern in plain English |
| `pattern()`, `group_count()`, `flags()` | the classic text, how many groups it has (counting the whole match) and its flags |
| `set_step_limit(n)`, `gave_up()` | see below |
| `Regex::escape(text)` | `text` with every special character escaped, to put it in classic text |

The older names still work and do the same: `search` is `find`, `search_from` is `find_from`, `match_at` is `find_at`, `whole` is `match_whole` and `replace` is `replace_all`.

Some patterns, like `^(a|aa)+$`, take an enormous time on some texts in every engine like this one. Instead of hanging, a search stops after 20 million steps (change it with `set_step_limit`) and finds nothing, and `gave_up()` is `true`. `x++` and `(?>...)` in a pattern avoid the problem.

`explain()` turns the hardest patterns into a list:

```text
1. the start of the text
2. group 1 ("user"), which is one or more of: a letter, digit or underscore (a-z, A-Z, 0-9, _) or '.'
3. '@'
4. one or more of:
   - group 2, which is:
     - one or more of: a letter, digit or underscore (a-z, A-Z, 0-9, _)
     - '.'
5. at least 2 of: 'a' to 'z'
6. the end of the text
```

## Match

A `Match` is what `search` and the others give back. `found()` (or using it as a `bool`) says whether there was one. It keeps its own copy of the text, so it stays valid however long you keep it.

| Method | Gives |
|---|---|
| `value()` | the matched text |
| `group(n)`, `named("name")` | a group's text, or `""` if it didn't take part |
| `has_group(n)`, `has_named("name")` | whether it took part |
| `start()`, `stop()`, `length()` | where the match is, in characters |
| `group_start(n)`, `group_stop(n)` | where a group is, or `-1` |
| `before()`, `after()` | the text before and after the match |
| `group_count()` | how many groups, counting the whole match as group 0 |

## Flags

Flags change how a `Regex` matches. Add them as steps, `Regex("colou?r").ignore_case().multiline()`, or as numbers added together, `Regex("colou?r", std::regex::ignore_case + std::regex::multiline)`. A flag covers the whole `Regex`, wherever it's added in a chain; for one part only, write the letter inside classic text: `(?i)` for the rest of it, or `(?i:...)` for one part.

| Flag | Letter | Effect |
|---|---|---|
| `ignore_case` | `i` | `a` matches `A`, `é` matches `É` |
| `multiline` | `m` | `^` and `$` match at every line, not just the ends of the text |
| `dot_all` | `s` | `.` matches line breaks too |
| `extended` | `x` | spaces and `# comments` in the pattern are ignored |
| `unicode_classes` | `u` | `\d`, `\w`, `\s` and `\b` understand every script instead of only ASCII |

## Pattern

`Pattern` is the older step-by-step builder. It still works, but `Regex` now builds patterns the same way and can be used straight away, so new code doesn't need it. `compile()` turns a `Pattern` into a `Regex`.

| Pattern | Regex |
|---|---|
| `Pattern::literal(t)`, `p.and_then_literal(t)` | `Regex::literal(t)`, `r.and_then(t)` |
| `Pattern::one_of(set)`, `one_of_chars("abc")`, `not_one_of("abc")` | `Regex::any_of(set)`, `any_of("abc")`, `none_of("abc")` |
| `whitespace()`, `word_character()`, `any_character()`, `any_except_newline()` | `space()`, `word_char()`, `any_char()`, `any_but_newline()` |
| `start_of_text()`, `end_of_text()`, `start_of_line()`, `end_of_line()`, `word_boundary()` | `text_start()`, `text_end()`, `line_start()`, `line_end()`, `word_edge()` |
| `same_as_group(n)`, `times_between(a, b)`, `capture_as(name)`, `whole()` | `same_as(n)`, `times(a, b)`, `capture(name)`, `whole_text()` |
| `compile_with(flags)` | `with_flags(flags)` |

## Shortcuts

`std::regex::matches(pattern, text)`, `contains(pattern, text)`, `search(pattern, text)`, `count(pattern, text)`, `find_all(pattern, text)`, `split(pattern, text)`, `replace(pattern, text, with)` and `explain(pattern)` do one thing with classic regex text without keeping a `Regex` around.

## Reference

Every public name in `regex`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::regex`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `ignore_case` (constant) | `= 1` | `constexpr unsigned long int` | Flag `i`: letters match either case, including outside ASCII |
| `multiline` (constant) | `= 2` | `constexpr unsigned long int` | Flag `m`: `^` and `$` match at every line |
| `dot_all` (constant) | `= 4` | `constexpr unsigned long int` | Flag `s`: `.` matches line breaks too |
| `extended` (constant) | `= 8` | `constexpr unsigned long int` | Flag `x`: spaces and `# comments` in the pattern are ignored |
| `unicode_classes` (constant) | `= 16` | `constexpr unsigned long int` | Flag `u`: `\d`, `\w`, `\s` and `\b` understand every script |
| `matches` | `(const string&: pattern, const string&: subject)` | `bool` | Whether the whole of `subject` fits `pattern` |
| `search` | `(const string&: pattern, const string&: subject)` | `Match` | The first match of `pattern` in `subject` |
| `replace` | `(const string&: pattern, const string&: subject, const string&: replacement)` | `string` | `subject` with every match of `pattern` replaced; `replacement` can use `$1`, `$<name>`, `$&` and the rest |
| `explain` | `(const string&: pattern)` | `string` | The pattern described in plain English |
| `contains` | `(const string&: pattern, const string&: subject)` | `bool` | Whether `pattern` fits anywhere in `subject` |
| `count` | `(const string&: pattern, const string&: subject)` | `unsigned long int` | How many matches there are |
| `find_all` | `(const string&: pattern, const string&: subject)` | `std::collections::Vector<Match>` | Every match |
| `split` | `(const string&: pattern, const string&: subject)` | `std::collections::Vector<string>` | The pieces between matches |

### `std::regex::Match` (class)

One match: the matched text, its groups and where they are.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Match(...)` | `()` | — | No match |
| `found` | `()` | `bool` | Whether there was a match |
| `value` | `()` | `string` | The matched text |
| `group` | `(unsigned long int: index)` | `string` | Group `index`'s text, or `""` if it didn't take part |
| `named` | `(const string&: name)` | `string` | A named group's text, or `""` if it didn't take part |
| `has_group` | `(unsigned long int: index)` | `bool` | Whether group `index` took part |
| `has_named` | `(const string&: name)` | `bool` | Whether a named group took part |
| `group_count` | `()` | `unsigned long int` | How many groups, counting the whole match as group 0 |
| `start` | `()` | `unsigned long int` | Where the match starts, in characters |
| `stop` | `()` | `unsigned long int` | Where the match ends, in characters |
| `length` | `()` | `unsigned long int` | The match's length, in characters |
| `group_start` | `(unsigned long int: index)` | `unsigned long int` | Where group `index` starts, or `-1` |
| `group_stop` | `(unsigned long int: index)` | `unsigned long int` | Where group `index` ends, or `-1` |
| `before` | `()` | `string` | The text before the match |
| `after` | `()` | `string` | The text after the match |
| `operator bool` | `()` | `bool` | The same as `found()` |

### `std::regex::Regex` (class)

A compiled regular expression with flags. A bad pattern doesn't throw; `ok()` is false and `error()` says why.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Regex(...)` | `()`<br>`(const string&: pattern)`<br>`(const string&: pattern, unsigned long int: flags)` | — | An empty regex, or `pattern` with optional flags added together |
| `literal` (static) | `(const string&: words)` | `Regex` | That text, exactly |
| `any_of` (static) | `(const string&: chars)`<br>`(const CharSet&: set)` | `Regex` | One of the characters |
| `none_of` (static) | `(const string&: chars)`<br>`(const CharSet&: set)` | `Regex` | One character that isn't one of them |
| `digit`, `letter`, `space`, `word_char` (static) | `()` | `Regex` | One digit, letter, whitespace character, or letter/digit/`_` |
| `any_char`, `any_but_newline` (static) | `()` | `Regex` | Any one character, including or not including line breaks |
| `text_start`, `text_end`, `line_start`, `line_end`, `word_edge` (static) | `()` | `Regex` | The start or end of the text or of a line, or a word boundary |
| `either` (static) | `(const Regex&: a, const Regex&: b)` | `Regex` | `a` or `b` |
| `same_as` (static) | `(const string&: group_name)`<br>`(unsigned long int: group_number)` | `Regex` | The same text a group matched |
| `digits` (static) | `(unsigned long int: at_least)` | `Regex` | At least `at_least` digits |
| `integer_number`, `unsigned_integer`, `decimal_number`, `identifier`, `hex_number`, `hex_color`, `email`, `word` (static) | `()` | `Regex` | Ready-made patterns |
| `and_then` | `(const Regex&: next)`<br>`(const string&: words)`<br>`(const CharSet&: set)` | `Regex` | This followed by `next`, exact text or one character of `set` |
| `or_else` | `(const Regex&: other)`<br>`(const string&: words)`<br>`(const CharSet&: set)` | `Regex` | This or the other |
| `optional`, `one_or_more`, `zero_or_more` | `()` | `Regex` | Repeated zero or one, one or more, or any number of times |
| `times` | `(unsigned long int: n)`<br>`(unsigned long int: min, unsigned long int: max)` | `Regex` | Exactly `n` times, or from `min` to `max` |
| `at_least`, `at_most` | `(unsigned long int: n)` | `Regex` | `n` or more, or up to `n` times |
| `as_few_as_possible`, `no_backtracking` | `()` | `Regex` | How the repeat behaves |
| `capture` | `()`<br>`(const string&: name)` | `Regex` | A numbered or named group around this |
| `group` | `()` | `Regex` | A group that doesn't capture |
| `followed_by`, `not_followed_by`, `preceded_by`, `not_preceded_by` | `(const Regex&: other)` | `Regex` | Looks around without taking any text |
| `whole_text` | `()` | `Regex` | The entire text has to match |
| `ignore_case`, `multiline`, `dot_all`, `extended`, `unicode_classes` | `()` | `Regex` | The same regex with that flag |
| `with_flags` | `(unsigned long int: flags)` | `Regex` | The same regex with these flags added |
| `flags` | `()` | `unsigned long int` | The flags, added together |
| `ok` | `()` | `bool` | Whether the pattern made sense |
| `error` | `()` | `string` | What's wrong with the pattern, such as `"this ( is never closed"` |
| `error_position` | `()` | `unsigned long int` | Where in the pattern the error is |
| `pattern` | `()` | `string` | The pattern text |
| `group_count` | `()` | `unsigned long int` | How many groups it has, counting the whole match |
| `gave_up` | `()` | `bool` | Whether the last search hit the step limit and stopped |
| `set_step_limit` | `(unsigned long int: steps)` | `void` | How many steps a search may take before it gives up (20 million by default) |
| `matches` | `(const string&: subject)` | `bool` | Whether the whole text fits |
| `contains` | `(const string&: subject)` | `bool` | Whether it fits anywhere in the text |
| `whole` | `(const string&: subject)` | `Match` | The match of the whole text |
| `search` | `(const string&: subject)` | `Match` | The first match |
| `find` | `(const string&: subject)` | `Match` | The first match (the same as `search`) |
| `find_from` | `(const string&: subject, unsigned long int: start)` | `Match` | The first match at or after `start` (the same as `search_from`) |
| `find_at` | `(const string&: subject, unsigned long int: position)` | `Match` | A match that starts exactly at `position` (the same as `match_at`) |
| `match_whole` | `(const string&: subject)` | `Match` | The match of the whole text (the same as `whole`) |
| `replace_all` | `(const string&: subject, const string&: replacement)` | `string` | The text with every match replaced (the same as `replace`) |
| `search_from` | `(const string&: subject, unsigned long int: start)` | `Match` | The first match at or after `start` |
| `match_at` | `(const string&: subject, unsigned long int: position)` | `Match` | A match that starts exactly at `position` |
| `count` | `(const string&: subject)` | `unsigned long int` | How many matches there are |
| `replace` | `(const string&: subject, const string&: replacement)` | `string` | The text with every match replaced; `replacement` can use `$1`, `$<name>`, `$&`, `` $` ``, `$'` and `$$` |
| `replace_first` | `(const string&: subject, const string&: replacement)` | `string` | The text with the first match replaced |
| `replace_count` | `(const string&: subject, const string&: replacement, unsigned long int: limit)` | `string` | The text with at most `limit` matches replaced |
| `explain` | `()` | `string` | The pattern described in plain English |
| `escape` (static) | `(const string&: literal)` | `string` | `literal` with every special character escaped, to match it exactly |
| `find_all` | `(const string&: subject)` | `std::collections::Vector<Match>` | Every match |
| `split` | `(const string&: subject)` | `std::collections::Vector<string>` | The pieces between matches; captured groups are kept between them |

### `std::regex::CharSet` (class)

A set of characters built by allowing and disabling kinds, such as for blocking keys in a text box.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `CharSet(...)` | `()` | — | An empty set |
| `everything` (static) | `()` | `CharSet` | Every character |
| `nothing` (static) | `()` | `CharSet` | No characters |
| `of` (static) | `(const string&: chars)` | `CharSet` | Exactly the characters in `chars` |
| `between` (static) | `(char: first, char: last)` | `CharSet` | The characters from `first` to `last` |
| `digits` (static) | `()` | `CharSet` | Decimal digits in any script |
| `numbers` (static) | `()` | `CharSet` | Digits plus other number characters such as `½`, `²` and Roman numerals |
| `letters` (static) | `()` | `CharSet` | Letters in any script |
| `uppercase` (static) | `()` | `CharSet` | Uppercase letters |
| `lowercase` (static) | `()` | `CharSet` | Lowercase letters |
| `spaces` (static) | `()` | `CharSet` | All whitespace, including line breaks |
| `punctuation` (static) | `()` | `CharSet` | Punctuation |
| `symbols` (static) | `()` | `CharSet` | Symbols such as `$`, `+` and `©` |
| `special_characters` (static) | `()` | `CharSet` | Punctuation and symbols together |
| `emoji` (static) | `()` | `CharSet` | Pictographs and flags (not `#`, `*` or digits) |
| `hex_digits` (static) | `()` | `CharSet` | `0`-`9`, `a`-`f` and `A`-`F` |
| `word_characters` (static) | `()` | `CharSet` | Letters, digits and `_` |
| `ascii` (static) | `()` | `CharSet` | The 128 ASCII characters |
| `allow` | `(const string&: chars)` | `CharSet&` | Adds the characters in `chars` |
| `disable` | `(const string&: chars)` | `CharSet&` | Takes away the characters in `chars` |
| `allow_char` | `(char: c)` | `CharSet&` | Adds one character |
| `disable_char` | `(char: c)` | `CharSet&` | Takes away one character |
| `allow_range` | `(char: first, char: last)` | `CharSet&` | Adds a range |
| `disable_range` | `(char: first, char: last)` | `CharSet&` | Takes away a range |
| `allow_set` | `(const CharSet&: other)` | `CharSet&` | Adds every character of another set |
| `disable_set` | `(const CharSet&: other)` | `CharSet&` | Takes away every character of another set |
| `united` | `(const CharSet&: other)` | `CharSet` | A new set of the characters in either |
| `without` | `(const CharSet&: other)` | `CharSet` | A new set of the characters in this one but not `other` |
| `common` | `(const CharSet&: other)` | `CharSet` | A new set of the characters in both |
| `allow_digits` | `()` | `CharSet&` | Adds digits |
| `disable_digits` | `()` | `CharSet&` | Takes away digits |
| `allow_numbers` | `()` | `CharSet&` | Adds number characters |
| `disable_numbers` | `()` | `CharSet&` | Takes away number characters |
| `allow_letters` | `()` | `CharSet&` | Adds letters |
| `disable_letters` | `()` | `CharSet&` | Takes away letters |
| `allow_uppercase` | `()` | `CharSet&` | Adds uppercase letters |
| `disable_uppercase` | `()` | `CharSet&` | Takes away uppercase letters |
| `allow_lowercase` | `()` | `CharSet&` | Adds lowercase letters |
| `disable_lowercase` | `()` | `CharSet&` | Takes away lowercase letters |
| `allow_spaces` | `()` | `CharSet&` | Adds whitespace |
| `disable_spaces` | `()` | `CharSet&` | Takes away whitespace |
| `allow_newlines` | `()` | `CharSet&` | Adds line breaks |
| `disable_newlines` | `()` | `CharSet&` | Takes away line breaks |
| `allow_punctuation` | `()` | `CharSet&` | Adds punctuation |
| `disable_punctuation` | `()` | `CharSet&` | Takes away punctuation |
| `disable_punctuation_except` | `(const string&: keep)` | `CharSet&` | Takes away punctuation except the characters in `keep` |
| `allow_symbols` | `()` | `CharSet&` | Adds symbols |
| `disable_symbols` | `()` | `CharSet&` | Takes away symbols |
| `disable_symbols_except` | `(const string&: keep)` | `CharSet&` | Takes away symbols except the characters in `keep` |
| `allow_special` | `()` | `CharSet&` | Adds punctuation and symbols |
| `disable_special` | `()` | `CharSet&` | Takes away punctuation and symbols, but keeps `.` so decimals still work |
| `disable_special_except` | `(const string&: keep)` | `CharSet&` | Takes away punctuation and symbols except exactly the characters in `keep` |
| `allow_emoji` | `()` | `CharSet&` | Adds emoji |
| `disable_emoji` | `()` | `CharSet&` | Takes away emoji |
| `allow_control` | `()` | `CharSet&` | Adds control characters |
| `disable_control` | `()` | `CharSet&` | Takes away control characters |
| `only_ascii` | `()` | `CharSet&` | Takes away everything outside ASCII |
| `allow_hex_digits` | `()` | `CharSet&` | Adds hex digits |
| `contains` | `(char: c)` | `bool` | Whether `c` is in the set |
| `accepts` | `(const string&: subject)` | `bool` | Whether every character of `subject` is in the set |
| `first_rejected` | `(const string&: subject)` | `unsigned long int` | Where the first character not in the set is, or `-1` |
| `filter` | `(const string&: subject)` | `string` | `subject` with the characters not in the set taken out |
| `inverted` | `()` | `CharSet` | Everything the set doesn't contain |
| `to_regex` | `()` | `string` | The set as a regex class |
| `describe` | `()` | `string` | The set described in plain English |
| `any_in` | `(const string&: subject)` | `bool` | Whether at least one character of `subject` is in the set |
| `first_in` | `(const string&: subject)` | `unsigned long int` | Where the first character in the set is, or `-1` |
| `last_in` | `(const string&: subject)` | `unsigned long int` | Where the last character in the set is, or `-1` |
| `count_in` | `(const string&: subject)` | `unsigned long int` | How many characters of `subject` are in the set |
| `remove_from` | `(const string&: subject)` | `string` | `subject` with the set's characters taken out |
| `replace_in` | `(const string&: subject, const string&: with)` | `string` | `subject` with each of the set's characters replaced by `with` |
| `trim` | `(const string&: subject)` | `string` | `subject` with the set's characters taken off both ends |
| `trim_start` | `(const string&: subject)` | `string` | The same, at the start only |
| `trim_end` | `(const string&: subject)` | `string` | The same, at the end only |
| `split` | `(const string&: subject)` | `std::collections::Vector<string>` | The pieces between runs of the set's characters, without empty pieces |

### `std::regex::Pattern` (class)

The older step-by-step builder; `Regex` now does the same. `compile()` turns it into a `Regex`.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Pattern(...)` | `()` | — | A pattern that matches the empty text |
| `literal` (static) | `(const string&: words)` | `Pattern` | That text, exactly |
| `one_of` (static) | `(const CharSet&: set)` | `Pattern` | One character from a `CharSet` |
| `one_of_chars` (static) | `(const string&: chars)` | `Pattern` | One of the characters in `chars` |
| `not_one_of` (static) | `(const string&: chars)` | `Pattern` | One character that isn't in `chars` |
| `any_character` (static) | `()` | `Pattern` | Any one character, including line breaks |
| `any_except_newline` (static) | `()` | `Pattern` | Any one character except a line break |
| `digit` (static) | `()` | `Pattern` | One digit |
| `letter` (static) | `()` | `Pattern` | One letter |
| `whitespace` (static) | `()` | `Pattern` | One whitespace character |
| `word_character` (static) | `()` | `Pattern` | One letter, digit or `_` |
| `start_of_text` (static) | `()` | `Pattern` | The start of the text |
| `end_of_text` (static) | `()` | `Pattern` | The end of the text |
| `start_of_line` (static) | `()` | `Pattern` | The start of a line |
| `end_of_line` (static) | `()` | `Pattern` | The end of a line |
| `word_boundary` (static) | `()` | `Pattern` | A place between a word character and something else |
| `either` (static) | `(const Pattern&: a, const Pattern&: b)` | `Pattern` | `a` or `b` |
| `same_as` (static) | `(const string&: group_name)` | `Pattern` | The same text a named group matched |
| `same_as_group` (static) | `(unsigned long int: number)` | `Pattern` | The same text group `number` matched |
| `raw` (static) | `(const string&: regex)` | `Pattern` | Classic regex syntax, to mix in |
| `digits` (static) | `(unsigned long int: at_least)` | `Pattern` | At least `at_least` digits |
| `integer_number` (static) | `()` | `Pattern` | An integer with an optional sign |
| `unsigned_integer` (static) | `()` | `Pattern` | An integer with no sign |
| `decimal_number` (static) | `()` | `Pattern` | A number with an optional sign and fraction |
| `identifier` (static) | `()` | `Pattern` | A letter or `_` followed by letters, digits and `_` |
| `hex_number` (static) | `()` | `Pattern` | A hexadecimal number |
| `hex_color` (static) | `()` | `Pattern` | A CSS hex color such as `#ff8000` |
| `email` (static) | `()` | `Pattern` | An email address |
| `word` (static) | `()` | `Pattern` | One or more word characters |
| `and_then` | `(const Pattern&: next)` | `Pattern` | This pattern followed by `next` |
| `and_then_literal` | `(const string&: words)` | `Pattern` | This pattern followed by exact text |
| `or_else` | `(const Pattern&: other)` | `Pattern` | This pattern or `other` |
| `optional` | `()` | `Pattern` | This pattern zero or one time |
| `one_or_more` | `()` | `Pattern` | This pattern one or more times |
| `zero_or_more` | `()` | `Pattern` | This pattern zero or more times |
| `times` | `(unsigned long int: n)` | `Pattern` | This pattern exactly `n` times |
| `times_between` | `(unsigned long int: min, unsigned long int: max)` | `Pattern` | This pattern from `min` to `max` times |
| `at_least` | `(unsigned long int: n)` | `Pattern` | This pattern `n` or more times |
| `at_most` | `(unsigned long int: n)` | `Pattern` | This pattern up to `n` times |
| `as_few_as_possible` | `()` | `Pattern` | The repeat takes as little as it can |
| `no_backtracking` | `()` | `Pattern` | The repeat takes as much as it can and never gives any back |
| `capture` | `()` | `Pattern` | A numbered group around this pattern |
| `capture_as` | `(const string&: name)` | `Pattern` | A named group around this pattern |
| `group` | `()` | `Pattern` | A group that doesn't capture |
| `followed_by` | `(const Pattern&: next)` | `Pattern` | Matches only when `next` comes after, without taking it |
| `not_followed_by` | `(const Pattern&: next)` | `Pattern` | Matches only when `next` doesn't come after |
| `preceded_by` | `(const Pattern&: before)` | `Pattern` | Matches only when `before` comes just before |
| `not_preceded_by` | `(const Pattern&: before)` | `Pattern` | Matches only when `before` doesn't come just before |
| `whole` | `()` | `Pattern` | The entire text has to match |
| `to_regex` | `()` | `string` | The classic regex text |
| `compile` | `()` | `Regex` | The pattern as a `Regex` |
| `compile_with` | `(unsigned long int: flags)` | `Regex` | The pattern as a `Regex` with flags |
| `matches` | `(const string&: subject)` | `bool` | Whether the whole text fits |
| `explain` | `()` | `string` | The pattern described in plain English |
