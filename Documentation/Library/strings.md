# strings

`strings` has the string helpers that C++ and Fizmo programs reach for: splitting, joining, replacing, padding, changing case, testing what a string holds, comparing without case, and more, plus tests for single characters.

```walnut
import module.strings
```

Everything is in the namespace `std::strings`. Every function also works as a method on the string (or character) it takes first, so these two lines do the same thing:

```walnut
import module.strings

function main() -> int {
    auto: a = std::strings::split("a,b,c", ",");
    auto: b = "a,b,c".split(",");
    return 0;
} end function main
```

The functions work on both `string` and `text`, and give back the same type they were given. Positions and counts are in characters (code points), as everywhere else in Walnut, and the letter tests and case changes follow Unicode, using Fizmo's Unicode tables. The [built-in methods](../../documentation.md#methods-on-built-in-values) (`length`, `substr`, `find`, `contains`, `starts_with`, `ends_with`, `to_upper`, `to_lower`, `trim` and the rest) always come first when a name is the same, so `s.to_upper()` is the built-in one and `std::strings::to_upper(s)` is the full Unicode one (`"straße"` becomes `"STRASSE"`).

## Contents

1. [A first example](#a-first-example)
2. [Searching](#searching)
3. [Splitting and joining](#splitting-and-joining)
4. [Replacing and removing](#replacing-and-removing)
5. [Trimming and case](#trimming-and-case)
6. [Building and cutting](#building-and-cutting)
7. [Testing](#testing)
8. [Comparing](#comparing)
9. [Characters one at a time](#characters-one-at-a-time)
10. [WhereQuery on strings](#wherequery-on-strings)
11. [Single characters](#single-characters)

## A first example

```walnut
import module.strings
import module.io

function main() -> int {
    string: line = "  apples, pears ,figs  ";
    auto: parts = line.split(",");
    for (unsigned long int: i = 0; i < parts.size(); ++i) {
        parts[i] = parts[i].trim().capitalize();
    }
    string: joined = std::strings::join(parts, " | ");
    std::io::println(joined);
    std::io::println("42".pad_left(6, '0'), " ", "snake_case_name".snake_to_camel(), " ", "kitten".levenshtein("sitting"));
    return 0;
} end function main
```

This prints `Apples | Pears | Figs` and `000042 snakeCaseName 3`.

## Searching

`needle` can be a `string`, a `text` or a `char`. A position of `std::npos` means "not found".

| Function | Gives |
|---|---|
| `find(s, needle)`, `find_from(s, needle, start)` | The position of the first match, from the start or from `start` |
| `rfind(s, needle)`, `find_last(s, needle)` | The position of the last match |
| `find_nth(s, needle, n)` | The position of match number `n` (counting from `0`) |
| `find_all(s, needle)` | A `Vector<long int>` of every position |
| `count(s, needle)` | How many times `needle` appears, without overlaps |
| `contains(s, needle)`, `starts_with(s, needle)`, `ends_with(s, needle)` | `bool` |
| `find_first_of(s, chars)`, `find_last_of(s, chars)` | The first or last position of any character in `chars` |
| `find_first_not_of(s, chars)`, `find_last_not_of(s, chars)` | The first or last position of a character not in `chars` |
| `contains_any(s, chars)` | Whether any character of `chars` is in `s` |

As methods, `find` is the built-in one, which gives `undefined` instead of `std::npos` when there's no match; `find_from` and the others come from `strings`.

## Splitting and joining

Splitting gives a [`Vector`](collections.md#vector) of the same string type.

| Function | Gives |
|---|---|
| `split(s, separator)` | The pieces between each `separator`, keeping empty ones: `"a,,b".split(",")` is `"a" "" "b"`. An empty separator splits into single characters |
| `split_n(s, separator, n)` | At most `n` pieces; the last one holds the rest |
| `split_any(s, chars)` | Splits at any character in `chars` |
| `split_whitespace(s)` | The pieces between runs of spaces, tabs and line breaks, without empty ones |
| `lines(s)` | The lines, without their `\n` or `\r\n` |
| `words(s)` | The words: runs of letters, digits, `_` and `'` |
| `chunks(s, n)` | Pieces of `n` characters (the last may be shorter) |
| `chars(s)` | A `Vector<char>` of the characters |
| `join(parts, separator)`, `separator.join(parts)` | The pieces with `separator` between them |
| `concat(parts)` | The pieces with nothing between them |

## Replacing and removing

| Function | Gives |
|---|---|
| `replace(s, old_text, new_text)` | Every `old_text` replaced |
| `replace_first(s, old_text, new_text)`, `replace_last(...)` | Only the first or last one |
| `replace_n(s, old_text, new_text, n)` | The first `n` |
| `remove(s, needle)` | Every `needle` taken out |
| `remove_prefix(s, prefix)`, `remove_suffix(s, suffix)` | `s` without the prefix or suffix, if it has it |
| `remove_if(s, pred)` | The characters that fail `pred` |
| `filter(s, pred)` | The characters that pass `pred` |

## Trimming and case

| Function | Gives |
|---|---|
| `trim(s)`, `trim_left(s)`, `trim_right(s)` (`ltrim`, `rtrim`) | Without whitespace at both ends, the start or the end |
| `trim_chars(s, chars)` | Without any of `chars` at either end |
| `normalize_whitespace(s)` | Trimmed, with every run of whitespace made one space |
| `to_upper(s)`, `to_lower(s)` | Every letter changed, including ones that change length (`ß` becomes `SS`) |
| `capitalize(s)` | The first letter in title case and the rest lower case |
| `title_case(s)` | Each word capitalized |
| `swap_case(s)` | Upper case made lower and lower case made upper |
| `camel_to_snake(s)`, `snake_to_camel(s)` | `myName` ↔ `my_name` |

## Building and cutting

| Function | Gives |
|---|---|
| `repeated(s, n)` | `n` copies of `s` |
| `pad_left(s, width, fill)`, `pad_right(...)`, `center(...)` | `s` padded with `fill` (a space if left out) to `width` characters |
| `zfill(s, width)` | Padded with zeros on the left, after any sign: `"-7".zfill(4)` is `"-007"` |
| `insert(s, index, piece)` | `piece` put in before position `index` |
| `erase(s, index, count)` | `count` characters (`1` if left out) taken out at `index` |
| `slice(s, start, stop)`, `substring(...)` | The characters from `start` up to `stop`; negative positions count from the end, so `"hello".slice(1, -1)` is `"ell"` |
| `left(s, n)`, `right(s, n)` | The first or last `n` characters |
| `truncate(s, width)`, `truncate(s, width, ellipsis)` | At most `width` characters, ending in `"..."` (or `ellipsis`) when cut |
| `indent(s, n)` | Every line indented by `n` spaces |
| `wrap(s, width)` | Line breaks added between words so no line is longer than `width` |
| `reverse(s)`, `reversed(s)` | The characters in reverse order |
| `sorted(s)` | The characters in order |
| `map_chars(s, func)` | Each character `c` replaced with `func(c)` |
| `escape(s)`, `unescape(s)` | Special characters written as `\n`, `\t`, `\"` and so on, and back |
| `url_encode(s)`, `url_decode(s)` | Percent-encoding for URLs |
| `char_at(s, i)` | The character at `i` |

## Testing

| Function | `true` when |
|---|---|
| `is_blank(s)` | `s` is empty or only whitespace |
| `is_digits(s)` | `s` is one or more of `0`–`9` |
| `is_integer(s)`, `is_number(s)` | `s` is a whole number, or any number such as `-2.5e3` |
| `is_alpha(s)`, `is_alnum(s)`, `is_hex(s)` | Every character is a letter, a letter or digit, or a hex digit (and there is at least one) |
| `is_upper(s)`, `is_lower(s)` | `s` has letters, all upper or all lower case |
| `is_ascii(s)` | Every character is ASCII |
| `is_palindrome(s)` | The letters and digits read the same both ways, ignoring case |
| `matches_glob(s, pattern)` | `s` matches a pattern with `*` (any run) and `?` (any one character) |

## Comparing

| Function | Gives |
|---|---|
| `equals_ignore_case(a, b)` | Whether they are equal ignoring case |
| `compare_ignore_case(a, b)` | `-1`, `0` or `1`, ignoring case |
| `starts_with_ignore_case(a, b)`, `ends_with_ignore_case(a, b)`, `contains_ignore_case(a, b)` | `bool`, ignoring case |
| `levenshtein(a, b)`, `distance(a, b)` | How many single-character changes turn one into the other |
| `common_prefix(a, b)`, `common_suffix(a, b)` | The start or end they share |
| `word_count(s)`, `line_count(s)` | How many words or lines |

## Characters one at a time

`count_if(s, pred)`, `all_of(s, pred)`, `any_of(s, pred)`, `none_of(s, pred)`, `find_if(s, pred)` and `for_each(s, func)` call `pred` or `func` with each `char`:

```walnut
import module.strings

function main() -> int {
    string: code = "A1-B22-C3";
    unsigned long int: digits = code.count_if([](char: c) -> bool { return c.is_digit(); });
    string: letters = code.filter([](char: c) -> bool { return c.is_alpha(); });
    unsigned long int: dash = code.find_if([](char: c) -> bool { return c == '-'; });
    return 0;
} end function main
```

Here `digits` is `4`, `letters` is `"ABC"` and `dash` is `2`.

## WhereQuery on strings

`where(s, pred)` and `where(s, c)` give a [WhereQuery](collections.md#wherequery) over the characters that pass `pred` or equal `c`, so they can be counted, read or changed in place. The string must be a variable, since the query changes it:

```walnut
import module.strings

function main() -> int {
    string: word = "banana";
    word.where('a').replace('o');
    unsigned long int: ns = word.where('n').count();
    word.where([](char: c) -> bool { return c == 'b'; }).remove();
    return 0;
} end function main
```

Here `ns` is `2` and `word` ends as `"onono"`.

## Single characters

These take one `char`, and also work as methods on a `char`, as in `c.is_digit()`.

| Function | Gives |
|---|---|
| `is_digit(c)`, `is_hex_digit(c)` | Whether `c` is a decimal digit, or a hex digit |
| `is_alpha(c)`, `is_letter(c)`, `is_alnum(c)` | Whether `c` is alphabetic, a letter, or a letter or digit |
| `is_space(c)`, `is_punct(c)` | Whether `c` is whitespace, or punctuation |
| `is_upper(c)`, `is_lower(c)` | Whether `c` is an upper or lower case letter |
| `is_ascii(c)` | Whether `c` is ASCII |
| `to_upper(c)`, `to_lower(c)` | `c` in upper or lower case |

## Reference

Every public name in `strings`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::strings`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `find<S, N>` | `(const S&: s, const N&: needle)` | `unsigned long int` | Where `needle` first appears, or `std::npos` |
| `find_from<S, N>` | `(const S&: s, const N&: needle, unsigned long int: start)` | `unsigned long int` | Where `needle` first appears at or after `start`, or `std::npos` |
| `rfind<S, N>` | `(const S&: s, const N&: needle)` | `unsigned long int` | Where `needle` last appears, or `std::npos` |
| `find_last<S, N>` | `(const S&: s, const N&: needle)` | `unsigned long int` | The same as `rfind` |
| `find_nth<S, N>` | `(const S&: s, const N&: needle, unsigned long int: nth)` | `unsigned long int` | Where the `nth` appearance of `needle` starts (counting from 0), or `std::npos` |
| `find_all<S, N>` | `(const S&: s, const N&: needle)` | `std::collections::Vector<unsigned long int>` | Where every appearance of `needle` starts |
| `count<S, N>` | `(const S&: s, const N&: needle)` | `unsigned long int` | How many times `needle` appears, not overlapping |
| `contains<S, N>` | `(const S&: s, const N&: needle)` | `bool` | Whether `needle` appears |
| `find_first_of<S>` | `(const S&: s, const S&: chars)` | `unsigned long int` | Where the first character from `chars` is, or `std::npos` |
| `find_last_of<S>` | `(const S&: s, const S&: chars)` | `unsigned long int` | Where the last character from `chars` is, or `std::npos` |
| `find_first_not_of<S>` | `(const S&: s, const S&: chars)` | `unsigned long int` | Where the first character not in `chars` is, or `std::npos` |
| `find_last_not_of<S>` | `(const S&: s, const S&: chars)` | `unsigned long int` | Where the last character not in `chars` is, or `std::npos` |
| `contains_any<S>` | `(const S&: s, const S&: chars)` | `bool` | Whether any character from `chars` appears |
| `starts_with<S, N>` | `(const S&: s, const N&: prefix)` | `bool` | Whether it begins with `prefix` |
| `ends_with<S, N>` | `(const S&: s, const N&: suffix)` | `bool` | Whether it ends with `suffix` |
| `split<S, N>` | `(const S&: s, const N&: separator)` | `std::collections::Vector<S>` | The pieces between each `separator` |
| `split_n<S, N>` | `(const S&: s, const N&: separator, unsigned long int: limit)` | `std::collections::Vector<S>` | At most `limit` pieces; the last one holds the rest |
| `split_whitespace<S>` | `(const S&: s)` | `std::collections::Vector<S>` | The pieces between runs of whitespace, with no empty ones |
| `split_any<S>` | `(const S&: s, const S&: chars)` | `std::collections::Vector<S>` | The pieces between any of the characters in `chars` |
| `lines<S>` | `(const S&: s)` | `std::collections::Vector<S>` | The lines, without their `\n` or `\r\n` |
| `words<S>` | `(const S&: s)` | `std::collections::Vector<S>` | The words: runs of letters, digits, `_` and `'` |
| `chunks<S>` | `(const S&: s, unsigned long int: size)` | `std::collections::Vector<S>` | Pieces of `size` characters (the last may be shorter) |
| `chars<S>` | `(const S&: s)` | `std::collections::Vector<char>` | Each character |
| `join<S, N>` | `(const std::collections::Vector<S>&: parts, const N&: separator)`<br>`(const S&: separator, const std::collections::Vector<S>&: parts)` | `S` | The parts with `separator` between them |
| `concat<S>` | `(const std::collections::Vector<S>&: parts)` | `S` | The parts joined with nothing between them |
| `replace<S, N>` | `(const S&: s, const N&: old_text, const N&: new_text)` | `S` | Every `old_text` replaced with `new_text` |
| `replace_first<S, N>` | `(const S&: s, const N&: old_text, const N&: new_text)` | `S` | The first `old_text` replaced |
| `replace_last<S, N>` | `(const S&: s, const N&: old_text, const N&: new_text)` | `S` | The last `old_text` replaced |
| `replace_n<S, N>` | `(const S&: s, const N&: old_text, const N&: new_text, unsigned long int: limit)` | `S` | At most `limit` of them replaced, from the start |
| `remove<S, N>` | `(const S&: s, const N&: needle)` | `S` | Every `needle` taken out |
| `remove_prefix<S, N>` | `(const S&: s, const N&: prefix)` | `S` | `prefix` taken off the start, if it's there |
| `remove_suffix<S, N>` | `(const S&: s, const N&: suffix)` | `S` | `suffix` taken off the end, if it's there |
| `trim<S>` | `(const S&: s)` | `S` | Whitespace taken off both ends |
| `trim_left<S>` | `(const S&: s)` | `S` | Whitespace taken off the start |
| `trim_right<S>` | `(const S&: s)` | `S` | Whitespace taken off the end |
| `ltrim<S>` | `(const S&: s)` | `S` | The same as `trim_left` |
| `rtrim<S>` | `(const S&: s)` | `S` | The same as `trim_right` |
| `to_upper<S>` | `(const S&: s)`<br>`(char: c)` | `S`<br>`char` | In upper case |
| `to_lower<S>` | `(const S&: s)`<br>`(char: c)` | `S`<br>`char` | In lower case |
| `capitalize<S>` | `(const S&: s)` | `S` | The first letter in title case and the rest lower case |
| `title_case<S>` | `(const S&: s)` | `S` | Each word capitalized |
| `swap_case<S>` | `(const S&: s)` | `S` | Upper case made lower and lower made upper |
| `reverse<S>` | `(const S&: s)` | `S` | The characters in reverse order |
| `reversed<S>` | `(const S&: s)` | `S` | The same as `reverse` |
| `normalize_whitespace<S>` | `(const S&: s)` | `S` | Trimmed, with every run of whitespace made one space |
| `camel_to_snake<S>` | `(const S&: s)` | `S` | `camelCase` as `camel_case` |
| `snake_to_camel<S>` | `(const S&: s)` | `S` | `snake_case` as `snakeCase` |
| `url_encode<S>` | `(const S&: s)` | `S` | Percent-encoded for a URL |
| `url_decode<S>` | `(const S&: s)` | `S` | Percent-encoding undone |
| `escape<S>` | `(const S&: s)` | `S` | Special characters written as `\n`, `\t`, `\"` and so on |
| `unescape<S>` | `(const S&: s)` | `S` | `\n`, `\t`, `\"` and the rest turned back into characters |
| `trim_chars<S>` | `(const S&: s, const S&: chars)` | `S` | The characters in `chars` taken off both ends |
| `repeated<S>` | `(const S&: s, unsigned long int: times)` | `S` | The text `times` times over |
| `pad_left<S>` | `(const S&: s, unsigned long int: width, char: fill = ' ')` | `S` | Padded on the left with `fill` to `width` characters |
| `pad_right<S>` | `(const S&: s, unsigned long int: width, char: fill = ' ')` | `S` | Padded on the right with `fill` to `width` characters |
| `center<S>` | `(const S&: s, unsigned long int: width, char: fill = ' ')` | `S` | Padded on both sides with `fill` to `width` characters |
| `zfill<S>` | `(const S&: s, unsigned long int: width)` | `S` | Padded with zeros on the left, after any sign: `"-7"` becomes `"-007"` at width 4 |
| `insert<S>` | `(const S&: s, unsigned long int: index, const S&: piece)` | `S` | `piece` put in at `index` |
| `erase<S>` | `(const S&: s, unsigned long int: index, unsigned long int: count = 1)` | `S` | `count` characters taken out at `index` |
| `slice<S>` | `(const S&: s, unsigned long int: start, unsigned long int: stop)` | `S` | The characters from `start` up to `stop`; negative positions count from the end |
| `substring<S>` | `(const S&: s, unsigned long int: start, unsigned long int: stop)` | `S` | The same as `slice` |
| `left<S>` | `(const S&: s, unsigned long int: count)` | `S` | The first `count` characters |
| `right<S>` | `(const S&: s, unsigned long int: count)` | `S` | The last `count` characters |
| `truncate<S>` | `(const S&: s, unsigned long int: width)`<br>`(const S&: s, unsigned long int: width, const S&: ellipsis)` | `S` | At most `width` characters, ending in `"..."` (or `ellipsis`) when cut |
| `indent<S>` | `(const S&: s, unsigned long int: count)` | `S` | Every line indented by `count` spaces |
| `wrap<S>` | `(const S&: s, unsigned long int: width)` | `S` | Line breaks added between words so no line is longer than `width` |
| `is_blank<S>` | `(const S&: s)` | `bool` | True when empty or only whitespace |
| `is_digits<S>` | `(const S&: s)` | `bool` | True when every character is a digit and there is at least one |
| `is_alpha<S>` | `(const S&: s)`<br>`(char: c)` | `bool` | True when every character is a letter |
| `is_alnum<S>` | `(const S&: s)`<br>`(char: c)` | `bool` | True when every character is a letter or digit |
| `is_hex<S>` | `(const S&: s)` | `bool` | True when every character is a hex digit |
| `is_ascii<S>` | `(const S&: s)`<br>`(char: c)` | `bool` | True when every character is ASCII |
| `is_upper<S>` | `(const S&: s)`<br>`(char: c)` | `bool` | True when every letter is upper case |
| `is_lower<S>` | `(const S&: s)`<br>`(char: c)` | `bool` | True when every letter is lower case |
| `is_integer<S>` | `(const S&: s)` | `bool` | Whether it's a whole number, with an optional sign |
| `is_number<S>` | `(const S&: s)` | `bool` | Whether it's any number, such as `-2.5e3` |
| `is_palindrome<S>` | `(const S&: s)` | `bool` | Whether it reads the same backwards |
| `matches_glob<S>` | `(const S&: s, const S&: pattern)` | `bool` | Whether it matches a pattern with `*` (any run) and `?` (any one character) |
| `levenshtein<S>` | `(const S&: a, const S&: b)` | `unsigned long int` | How many single-character changes turn one into the other |
| `distance<S>` | `(const S&: a, const S&: b)` | `unsigned long int` | The same as `levenshtein` |
| `common_prefix<S>` | `(const S&: a, const S&: b)` | `S` | The longest start the two share |
| `common_suffix<S>` | `(const S&: a, const S&: b)` | `S` | The longest end the two share |
| `word_count<S>` | `(const S&: s)` | `unsigned long int` | How many words |
| `line_count<S>` | `(const S&: s)` | `unsigned long int` | How many lines |
| `equals_ignore_case<S>` | `(const S&: a, const S&: b)` | `bool` | Whether the two are equal apart from case |
| `starts_with_ignore_case<S>` | `(const S&: a, const S&: b)` | `bool` | `starts_with`, ignoring case |
| `ends_with_ignore_case<S>` | `(const S&: a, const S&: b)` | `bool` | `ends_with`, ignoring case |
| `contains_ignore_case<S>` | `(const S&: a, const S&: b)` | `bool` | `contains`, ignoring case |
| `compare_ignore_case<S>` | `(const S&: a, const S&: b)` | `long int` | Negative, zero or positive as `a` sorts before, with or after `b`, ignoring case |
| `count_if<S>` | `(const S&: s, std::Predicate<char>: pred)` | `unsigned long int` | How many characters pass `pred` |
| `all_of<S>` | `(const S&: s, std::Predicate<char>: pred)` | `bool` | Whether every character passes `pred` |
| `any_of<S>` | `(const S&: s, std::Predicate<char>: pred)` | `bool` | Whether any character passes `pred` |
| `none_of<S>` | `(const S&: s, std::Predicate<char>: pred)` | `bool` | Whether no character passes `pred` |
| `find_if<S>` | `(const S&: s, std::Predicate<char>: pred)` | `unsigned long int` | Where the first character that passes `pred` is, or `std::npos` |
| `filter<S>` | `(const S&: s, std::Predicate<char>: pred)` | `S` | Only the characters that pass `pred` |
| `remove_if<S>` | `(const S&: s, std::Predicate<char>: pred)` | `S` | The characters that pass `pred` taken out |
| `map_chars<S>` | `(const S&: s, std::Transform<char, char>: func)` | `S` | Each character replaced by `func(c)` |
| `for_each<S>` | `(const S&: s, function(char) -> void: func)` | `void` | Calls `func` on each character |
| `where<S>` | `(S&: s, std::Predicate<char>: pred)`<br>`(S&: s, char: c)` | `std::collections::WhereQuery<S, char>` | A `WhereQuery` over the characters that pass `pred` or equal `c`, to count, read or change them in place |
| `char_at<S>` | `(const S&: s, unsigned long int: index)` | `char` | The character at `index` |
| `sorted<S>` | `(const S&: s)` | `S` | The characters in sorted order |
| `is_digit` | `(char: c)` | `bool` | Whether `c` is a digit |
| `is_space` | `(char: c)` | `bool` | Whether `c` is whitespace |
| `is_punct` | `(char: c)` | `bool` | Whether `c` is punctuation |
| `is_letter` | `(char: c)` | `bool` | Whether `c` is a letter |
| `is_hex_digit` | `(char: c)` | `bool` | Whether `c` is a hex digit |
