# typography

`typography` describes how text looks: `TextStyle` holds the font, size, color, weight and decorations, and `TextMetrics` holds the measured size of some text. The [`graphics`](graphics.md) renderer draws and measures text with them. It's Fizmo's `fizmo::text`. (The module isn't called `text` because `text` is a Walnut keyword.)

```walnut
import module.typography
```

Everything is in the namespace `std::typography`.

## A first example

```walnut
import module.typography
import module.colors
import module.io

using std::typography::TextStyle;
using std::typography::FontWeight;

function main() -> int {
    TextStyle: title = TextStyle::make(32.0, std::colors::predefined::navy);
    title.set_font("Georgia");
    title.set_weight(FontWeight::bold);
    title.set_underline();
    std::io::println(title.font(), " ", title.size(), " ", title.color(), " ", title.bold(), " ", title.underline());
    std::io::println(TextStyle::is_font("Comic Sans MS"), " ", TextStyle::is_font("Not A Font"));
    return 0;
} end function main
```

This prints `Georgia 32 rgb(0, 0, 128) 1 1` and `1 0`.

## Styles

| Written | Gives |
|---|---|
| `TextStyle()` | A style with nothing set, so the defaults apply |
| `TextStyle::make(size, color = black)` | A size in pixels and a color |

| Method | Does |
|---|---|
| `set_font(name)`, `font()`, `clear_font()` | The font, by name: `"Arial"`, `"Times New Roman"`, `"Consolas"` and the rest. Case, spaces, `-` and `_` don't matter. Throws a [`typography_error`](#errors) for a name Fizmo doesn't know; `std::typography::font_names()` lists them and `TextStyle::is_font(name)` checks one |
| `set_size(px)`, `size()` | The size in pixels |
| `set_color(color)`, `color()` | The text color |
| `set_background(color)`, `clear_background()` | A color behind the text |
| `set_weight(weight)`, `weight()` | A `FontWeight`: `thin`, `extra_light`, `light`, `normal`, `medium`, `semi_bold`, `bold`, `extra_bold` or `black` |
| `set_bold(on = true)`, `bold()`, `set_italic(on = true)`, `italic()` | Shortcuts for bold and italic |
| `set_underline(on = true)`, `set_strikethrough(on = true)`, `set_overline(on = true)` | Lines through or around the text, with `underline()`, `strikethrough()` and `overline()` to read them |
| `set_letter_spacing(px)`, `set_word_spacing(px)`, `set_line_height(multiple)` | Spacing |
| `set_align(align)`, `align()` | A `TextAlign` for text in a box: `left`, `center`, `right` or `justify` |
| `set_overflow(overflow)` | A `TextOverflow` for text too big for its box: `visible`, `clip`, `ellipsis` or `word_wrap` |
| `set_transform(transform)` | A `TextTransform`: `none`, `uppercase`, `lowercase` or `capitalize` |
| `set_opacity(opacity)` | From 0.0 to 1.0 |
| `set_outline(color, width = 1.0)`, `clear_outline()` | An outline around each letter |
| `set_shadow(dx, dy, blur = 0.0, color = translucent black)`, `clear_shadow()` | A drop shadow |
| `set_max_lines(count)`, `set_indent(px)` | Limits and indents for text in a box |

## Measuring

`TextMetrics` is what the renderer's `measure_text` gives: the fields `width` and `height` in pixels, `ascent` (above the baseline) and `descent` (below it), and `is_empty()`.

## Errors

`set_font` throws a `std::errors::typography_error` for an unknown font. Its `what()` (or its `message` field) says which name it was.

## Reference

Every public name in `typography`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::typography_error` (class)

Thrown for a font name Fizmo doesn't know.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `typography_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::typography`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `font_names` | `()` | `std::collections::Vector<string>` | Every font name `set_font` accepts |

#### `FontWeight` (enum)

How heavy the letters are, from thin to black Values: `thin`, `extra_light`, `light`, `normal`, `medium`, `semi_bold`, `bold`, `extra_bold`, `black`.

#### `TextAlign` (enum)

How lines sit in their box: left, right, center or justified Values: `left`, `center`, `right`, `justify`.

#### `TextOverflow` (enum)

What happens to text too big for its box: `visible`, `clip`, `ellipsis` or `word_wrap` Values: `visible`, `clip`, `ellipsis`, `word_wrap`.

#### `TextTransform` (enum)

Case changes applied when drawing: `none`, `uppercase`, `lowercase` or `capitalize` Values: `none`, `uppercase`, `lowercase`, `capitalize`.

### `std::typography::TextMetrics` (struct)

The measured size of some text, as the renderer's `measure_text` gives it.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `width` (field) | | `unsigned long int` | The width in pixels |
| `height` (field) | | `unsigned long int` | The height in pixels |
| `ascent` (field) | | `unsigned long int` | How far the text reaches above the baseline |
| `descent` (field) | | `long int` | How far the text reaches below the baseline |
| `TextMetrics(...)` | `()`<br>`(unsigned long int: w, unsigned long int: h, unsigned long int: a, long int: d)` | — | Empty metrics, or the given width, height, ascent and descent |
| `is_empty` | `()` | `bool` | True when the text takes no space |
| `to_string` | `()` | `string` | The metrics as text |

### `std::typography::TextStyle` (class)

How text looks: font, size, color, weight, decorations, spacing and layout in a box.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TextStyle(...)` | `()`<br>`(float: size, unsigned long int: rgba)` | — | The default style, or a size in pixels and a packed RGBA color |
| `make` (static) | `(float: size, const Color&: color = Color(0, 0, 0))` | `TextStyle` | A style with a size in pixels and a color, black by default |
| `is_font` (static) | `(const string&: name)` | `bool` | Whether a font name is known |
| `set_font` | `(const string&: name)` | `void` | Sets the font by name, such as `"Arial"`. Case, spaces, `-` and `_` don't matter. Throws a `typography_error` for an unknown name |
| `font` | `()` | `string` | The font's name, or empty for the default font |
| `clear_font` | `()` | `void` | Goes back to the default font |
| `set_size` | `(float: px)` | `void` | Sets the size in pixels |
| `size` | `()` | `float` | The size in pixels |
| `set_bold` | `(bool: on = true)` | `void` | Turns bold on or off |
| `bold` | `()` | `bool` | Whether it's bold |
| `set_italic` | `(bool: on = true)` | `void` | Turns italic on or off |
| `italic` | `()` | `bool` | Whether it's italic |
| `set_underline` | `(bool: on = true)` | `void` | Turns underlining on or off |
| `underline` | `()` | `bool` | Whether it's underlined |
| `set_strikethrough` | `(bool: on = true)` | `void` | Turns the line through the text on or off |
| `strikethrough` | `()` | `bool` | Whether it's struck through |
| `set_overline` | `(bool: on = true)` | `void` | Turns the line above the text on or off |
| `overline` | `()` | `bool` | Whether it has a line above |
| `set_letter_spacing` | `(float: px)` | `void` | Extra space between letters, in pixels |
| `letter_spacing` | `()` | `float` | The extra space between letters |
| `set_word_spacing` | `(float: px)` | `void` | Extra space between words, in pixels |
| `set_line_height` | `(float: multiple)` | `void` | The line height as a multiple of the font size |
| `line_height` | `()` | `float` | The line height multiple |
| `set_opacity` | `(float: opacity)` | `void` | How opaque the text is, 0 to 1 |
| `clear_background` | `()` | `void` | Removes the background color |
| `clear_outline` | `()` | `void` | Removes the outline |
| `clear_shadow` | `()` | `void` | Removes the shadow |
| `set_max_lines` | `(unsigned long int: count)` | `void` | The most lines shown in a box |
| `set_indent` | `(float: px)` | `void` | Indents the first line of a box, in pixels |
| `set_color` | `(const Color&: c)` | `void` | Sets the text color |
| `color` | `()` | `Color` | The text color |
| `set_background` | `(const Color&: c)` | `void` | Sets a color behind the text |
| `set_weight` | `(FontWeight: weight)` | `void` | Sets the weight |
| `weight` | `()` | `FontWeight` | The weight |
| `set_align` | `(TextAlign: a)` | `void` | Sets how lines sit in their box |
| `align` | `()` | `TextAlign` | How lines sit in their box |
| `set_overflow` | `(TextOverflow: o)` | `void` | Sets what happens to text too big for its box |
| `set_transform` | `(TextTransform: t)` | `void` | Sets the case change applied when drawing |
| `set_outline` | `(const Color&: c, float: width = 1.0)` | `void` | Draws an outline of `width` pixels in color `c` around the letters |
| `set_shadow` | `(float: dx, float: dy, float: blur = 0.0, const Color&: c = Color(0, 0, 0, 128))` | `void` | Draws a shadow offset by `dx`, `dy`, blurred by `blur`, in color `c` |
