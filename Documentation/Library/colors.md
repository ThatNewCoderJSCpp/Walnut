# colors

`colors` has `Color`, an RGBA color with 8-bit channels, plus conversions to and from hex, HSL and HSV, color math (mixing, lightening, contrast) and the 148 CSS named colors. The `images`, `windows`, `graphics` and `typography` modules all use it.

```walnut
import module.colors
```

Everything is in the namespace `std::colors`. `using std::colors::Color;` brings in the class under its short name.

## A first example

```walnut
import module.colors
import module.io

using std::colors::Color;

function main() -> int {
    Color: orange = Color::from_hex("#ff8000");
    std::io::println(orange, " ", orange.to_hex(), " ", orange.to_hsl());
    std::io::println(orange.lighten(0.2), " ", std::colors::named("Rebecca Purple"), " ", std::colors::predefined::sky_blue);
    std::io::println(std::colors::predefined::red.lerp(std::colors::predefined::blue, 0.5), " ", std::colors::predefined::black.contrast_ratio(std::colors::predefined::white));
    return 0;
} end function main
```

This prints `rgb(255, 128, 0) #ff8000 hsl(30.11764705882352941176470588235294, 1, 0.5, 1)`, then `rgb(255, 179, 102) rgb(102, 51, 153) rgb(135, 206, 235)` and `rgb(128, 0, 128) 21`.

## Making one

| Written | Gives |
|---|---|
| `Color()` | Opaque black |
| `Color(r, g, b)`, `Color(r, g, b, a)` | Channels from 0 to 255; values outside that range are clamped |
| `Color::rgb(r, g, b)`, `Color::rgba(r, g, b, a)` | The same |
| `Color::gray(level)`, `Color::gray(level, a)` | A gray with all three channels at `level` |
| `Color::from_unit(r, g, b, a = 1.0)` | Channels from 0.0 to 1.0 |
| `Color::from_hex(text)` | `#rgb`, `#rgba`, `#rrggbb` or `#rrggbbaa`; the `#` is optional. Throws a [`color_error`](#errors) for anything else |
| `Color::from_hsl(hue, saturation, lightness, alpha = 1.0)`, `Color::from_hsl(hsl)` | Hue in degrees; the rest from 0.0 to 1.0 |
| `Color::from_hsv(hue, saturation, value, alpha = 1.0)`, `Color::from_hsv(hsv)` | The same, from hue, saturation and value |
| `Color::from_packed(n)` | From the 32-bit number `0xRRGGBBAA` that `packed()` gives |
| `Color::random()`, `Color::random(true)` | A random opaque color, or one with a random alpha too |
| `std::colors::named(name)` | A CSS color name. Case, spaces, `_` and `-` don't matter, so `"Rebecca Purple"` and `"rebeccapurple"` both work. Throws a `color_error` for an unknown name |
| `std::colors::parse(text)` | A hex color or a name |

Every CSS color is also a constant in `std::colors::predefined`, in snake case: `std::colors::predefined::alice_blue`, `std::colors::predefined::dark_slate_gray`, `std::colors::predefined::white` and so on, plus `std::colors::predefined::transparent`. `using namespace std::colors::predefined;` brings them all in under their short names. `std::colors::is_named(name)` checks a name.

`std::colors::predefined::all` is an array of every predefined color as a `NamedColor`, which has a `name` (the CSS name, such as `"aliceblue"`) and a `color`, in alphabetical order with `transparent` first. `countof(std::colors::predefined::all)` is 149. Use it to list the colors, for example in a color picker:

```walnut
import module.colors
import module.io

function main() -> int {
    for (const std::colors::predefined::NamedColor&: entry in std::colors::predefined::all) {
        std::io::println(entry.name, " ", entry.color.to_hex());
    }
    return 0;
} end function main
```

## Reading it

| Method | Gives |
|---|---|
| `r`, `g`, `b`, `a` (fields), `red()`, `green()`, `blue()`, `alpha()` | The channels, 0 to 255 |
| `red_unit()`, `green_unit()`, `blue_unit()`, `alpha_unit()` | The channels as floats from 0.0 to 1.0 |
| `to_hex()`, `to_hex(true)` | `"#rrggbb"`, or `"#rrggbbaa"` with the alpha |
| `to_string()` | `"rgb(r, g, b)"`, or `"rgba(r, g, b, a)"` when it isn't opaque |
| `packed()` | The color as one number, `0xRRGGBBAA` |
| `to_hsl()`, `to_hsv()` | An `HSL` or `HSV` struct, with the fields `hue`, `saturation`, `lightness` or `value`, and `alpha` |
| `hue()`, `saturation()`, `lightness()`, `brightness()` | Single parts of those |
| `luminance()` | Relative luminance from 0.0 to 1.0, as the WCAG contrast rules define it |
| `contrast_ratio(other)` | The WCAG contrast ratio, from 1 to 21 |
| `is_dark()`, `is_light()` | Whether black or white text would read better on it |
| `is_opaque()`, `is_transparent()` | Alpha of 255 or 0 |
| `distance(other)` | How far apart two colors are in RGB |
| `==`, `!=` | All four channels equal |

## New colors from old ones

These leave the color alone and give back a new one.

| Method | Gives |
|---|---|
| `with_red(v)`, `with_green(v)`, `with_blue(v)`, `with_alpha(v)` | One channel changed |
| `with_opacity(unit)` | The alpha set from 0.0 to 1.0 |
| `lerp(other, t)`, `mix(other, t = 0.5)` | Part way to `other`; `t` is from 0.0 to 1.0. `std::colors::lerp(x, y, t)` is the same |
| `lighten(amount)`, `darken(amount)` | Lightness moved by `amount` (0.0 to 1.0) |
| `saturate(amount)`, `desaturate(amount)` | Saturation moved by `amount` |
| `rotate_hue(degrees)`, `complement()` | The hue turned, or turned by 180 degrees |
| `grayscale()`, `inverted()` | Gray by perceived brightness, or each channel flipped |
| `blend_over(background)` | This color painted over `background`, using both alphas |
| `premultiplied()` | Each channel multiplied by the alpha |
| `+`, `-` | Channel by channel, clamped; the alpha is kept |
| `* k` | Each channel scaled by `k`; the alpha is kept |

## Errors

`from_hex`, `named` and `parse` throw a `std::errors::color_error` for text they can't read. Its `what()` (or its `message` field) says what was wrong:

```walnut
import module.colors
import module.io

function main() -> int {
    try {
        std::colors::Color: c = std::colors::named("blurple");
    } catch (const std::errors::color_error&: e) {
        std::io::println("problem: ", e.what());
    }
    return 0;
} end function main
```

This prints `problem: 'blurple' is not a color name`.

## Reference

Every public name in `colors`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::color_error` (class)

Thrown for hex text or a color name that can't be read.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `color_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::colors`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `named` | `(string_view: name)` | `Color` | A CSS color by name. Case, spaces, `_` and `-` don't matter. Throws a `color_error` for an unknown name |
| `is_named` | `(string_view: name)` | `bool` | Whether `name` is a CSS color name |
| `parse` | `(string_view: text_value)` | `Color` | A hex color or a CSS color name |
| `lerp` | `(const Color&: x, const Color&: y, float: t)` | `Color` | Part way from `x` to `y`, `t` from 0 to 1 |

### `std::colors::HSL` (struct)

A color as hue (degrees), saturation, lightness and alpha, the last three from 0 to 1.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `hue` (field) | | `float` | The hue in degrees |
| `saturation` (field) | | `float` | The saturation, 0 to 1 |
| `lightness` (field) | | `float` | The lightness, 0 to 1 |
| `alpha` (field) | | `float` | The alpha, 0 to 1 |
| `HSL(...)` | `()`<br>`(float: h, float: s, float: l, float: a = 1.0)` | — | All zero, or the given parts |
| `to_string` | `()` | `string` | Text such as `hsl(30, 1, 0.5, 1)` |

### `std::colors::HSV` (struct)

A color as hue (degrees), saturation, value and alpha, the last three from 0 to 1.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `hue` (field) | | `float` | The hue in degrees |
| `saturation` (field) | | `float` | The saturation, 0 to 1 |
| `value` (field) | | `float` | The value (brightness), 0 to 1 |
| `alpha` (field) | | `float` | The alpha, 0 to 1 |
| `HSV(...)` | `()`<br>`(float: h, float: s, float: v, float: a = 1.0)` | — | All zero, or the given parts |
| `to_string` | `()` | `string` | Text such as `hsv(30, 1, 1, 1)` |

### `std::colors::Color` (struct)

An RGBA color with 8-bit channels.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `r` (field) | | `unsigned int` | The red channel, 0 to 255 |
| `g` (field) | | `unsigned int` | The green channel, 0 to 255 |
| `b` (field) | | `unsigned int` | The blue channel, 0 to 255 |
| `a` (field) | | `unsigned int` | The alpha channel, 0 (transparent) to 255 (opaque) |
| `Color(...)` | `()`<br>`(unsigned long int: red, unsigned long int: green, unsigned long int: blue, unsigned long int: alpha = 255)` | — | Opaque black, or channels from 0 to 255, clamped |
| `rgb` (static) | `(unsigned long int: red, unsigned long int: green, unsigned long int: blue)` | `Color` | An opaque color from channels 0 to 255 |
| `rgba` (static) | `(unsigned long int: red, unsigned long int: green, unsigned long int: blue, unsigned long int: alpha)` | `Color` | A color from channels 0 to 255 |
| `from_unit` (static) | `(float: red, float: green, float: blue, float: alpha = 1.0)` | `Color` | A color from channels 0 to 1 |
| `gray` (static) | `(unsigned long int: level, unsigned long int: alpha = 255)` | `Color` | A gray with all three channels at `level` |
| `from_packed` (static) | `(unsigned long int: rgba)` | `Color` | A color from the 32-bit number `0xRRGGBBAA` |
| `from_hex` (static) | `(const string&: hex)` | `Color` | A color from `#rgb`, `#rgba`, `#rrggbb` or `#rrggbbaa`, the `#` optional. Throws a `color_error` for anything else |
| `from_hsl` (static) | `(float: hue, float: saturation, float: lightness, float: alpha = 1.0)`<br>`(const HSL&: c)` | `Color` | A color from hue (degrees), saturation, lightness and alpha, or from an `HSL` |
| `from_hsv` (static) | `(float: hue, float: saturation, float: value, float: alpha = 1.0)`<br>`(const HSV&: c)` | `Color` | A color from hue (degrees), saturation, value and alpha, or from an `HSV` |
| `random` (static) | `(bool: random_alpha = false)` | `Color` | A random opaque color, or one with a random alpha too |
| `red` | `()` | `unsigned int` | The red channel |
| `green` | `()` | `unsigned int` | The green channel |
| `blue` | `()` | `unsigned int` | The blue channel |
| `alpha` | `()` | `unsigned int` | The alpha channel |
| `red_unit` | `()` | `float` | The red channel from 0 to 1 |
| `green_unit` | `()` | `float` | The green channel from 0 to 1 |
| `blue_unit` | `()` | `float` | The blue channel from 0 to 1 |
| `alpha_unit` | `()` | `float` | The alpha channel from 0 to 1 |
| `packed` | `()` | `unsigned long int` | The color as one number, `0xRRGGBBAA` |
| `to_hex` | `(bool: include_alpha = false)` | `string` | `"#rrggbb"`, or `"#rrggbbaa"` with the alpha |
| `to_string` | `()` | `string` | `"rgb(r, g, b)"`, or `"rgba(r, g, b, a)"` when it isn't opaque |
| `to_hsl` | `()` | `HSL` | The color as an `HSL` |
| `to_hsv` | `()` | `HSV` | The color as an `HSV` |
| `hue` | `()` | `float` | The hue in degrees |
| `saturation` | `()` | `float` | The HSL saturation, 0 to 1 |
| `lightness` | `()` | `float` | The HSL lightness, 0 to 1 |
| `brightness` | `()` | `float` | The HSV value, 0 to 1 |
| `luminance` | `()` | `float` | Relative luminance from 0 to 1, as the WCAG contrast rules define it |
| `contrast_ratio` | `(const Color&: other)` | `float` | The WCAG contrast ratio with `other`, from 1 to 21 |
| `is_dark` | `()` | `bool` | Whether white text would read better on it than black |
| `is_light` | `()` | `bool` | Whether black text would read better on it than white |
| `is_opaque` | `()` | `bool` | True when the alpha is 255 |
| `is_transparent` | `()` | `bool` | True when the alpha is 0 |
| `with_red` | `(unsigned long int: v)` | `Color` | A copy with the red channel changed |
| `with_green` | `(unsigned long int: v)` | `Color` | A copy with the green channel changed |
| `with_blue` | `(unsigned long int: v)` | `Color` | A copy with the blue channel changed |
| `with_alpha` | `(unsigned long int: v)` | `Color` | A copy with the alpha changed |
| `with_opacity` | `(float: unit)` | `Color` | A copy with the alpha set from 0 to 1 |
| `lerp` | `(const Color&: other, float: t)` | `Color` | Part way to `other`, `t` from 0 to 1 |
| `mix` | `(const Color&: other, float: t = 0.5)` | `Color` | Part way to `other`, half way by default |
| `lighten` | `(float: amount)` | `Color` | A copy with the lightness raised by `amount` (0 to 1) |
| `darken` | `(float: amount)` | `Color` | A copy with the lightness lowered by `amount` (0 to 1) |
| `saturate` | `(float: amount)` | `Color` | A copy with the saturation raised by `amount` |
| `desaturate` | `(float: amount)` | `Color` | A copy with the saturation lowered by `amount` |
| `rotate_hue` | `(float: degrees)` | `Color` | A copy with the hue turned by `degrees` |
| `complement` | `()` | `Color` | A copy with the hue turned by 180 degrees |
| `grayscale` | `()` | `Color` | A gray of the same perceived brightness |
| `inverted` | `()` | `Color` | A copy with each channel flipped |
| `blend_over` | `(const Color&: background)` | `Color` | This color painted over `background`, using both alphas |
| `premultiplied` | `()` | `Color` | A copy with each channel multiplied by the alpha |
| `distance` | `(const Color&: other)` | `float` | How far apart two colors are in RGB |
| `operator==` | `(const Color&: o)` | `bool` | True when all four channels are equal |
| `operator!=` | `(const Color&: o)` | `bool` | True when the two differ |
| `operator+` | `(const Color&: o)` | `Color` | Channel by channel sum, clamped; the alpha is kept |
| `operator-` | `(const Color&: o)` | `Color` | Channel by channel difference, clamped; the alpha is kept |
| `operator*` | `(float: k)` | `Color` | Each channel scaled by `k`; the alpha is kept |

### `std::colors::predefined`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `all` (constant) |  | `const array[] NamedColor` | Every predefined color as a `NamedColor`, in alphabetical order with `transparent` first. Each CSS color is also a constant here, such as `std::colors::predefined::alice_blue` |

### `std::colors::predefined::NamedColor` (struct)

A CSS color name with its color.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `name` (field) | | `string` | The CSS name, such as `"aliceblue"` |
| `color` (field) | | `Color` | The color |
