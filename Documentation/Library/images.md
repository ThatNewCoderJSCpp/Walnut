# images

`images` has `Image`, a picture held in memory as RGBA pixels. Images load from and save to PNG, JPEG, BMP, GIF, WebP, TGA, QOI, ICO, PNM and other formats, and have pixel access, cropping, resizing, flipping, rotating and filters such as blur, grayscale and sepia. It's Fizmo's `BitmapImage`. The `graphics` module draws images and makes textures from them.

```walnut
import module.images
```

Everything is in the namespace `std::images`. Colors are [`std::colors::Color`](colors.md).

## A first example

```walnut
import module.images
import module.colors
import module.io

using std::images::Image;
using std::colors::Color;

function main() -> int {
    Image: img = Image::make(64, 32, std::colors::predefined::white);
    img.fill_rect(8, 8, 16, 16, std::colors::predefined::red);
    img.set_pixel(40, 10, Color(0, 128, 255));
    std::io::println(img.width(), " by ", img.height(), ", pixel (10, 10) is ", img.pixel(10, 10));
    Image: small = img.resized(16, 8).grayscale();
    std::io::println(small.width(), " ", small.pixel(4, 4));
    img.save("example.png");
    std::io::println(Image::load("example.png").pixel(40, 10));
    return 0;
} end function main
```

This prints `64 by 32, pixel (10, 10) is rgb(255, 0, 0)`, then `16 rgb(76, 76, 76)` and `rgb(0, 128, 255)`.

## Making and loading

| Written | Gives |
|---|---|
| `Image()` | An empty image (`is_empty()` is `true`) |
| `Image::make(width, height)`, `Image::make(width, height, fill)` | A new image, transparent or filled with a color. Throws an [`image_error`](#errors) for a size of 0 or less |
| `Image::load(path)` | The image in a file; the format is worked out from the file's contents. Throws an `image_error` when it can't be read |
| `Image::from_rgba(width, height, pixels)` | An image made from RGBA bytes, as a `Vector<std::hardware_uint8>` of `width * height * 4` bytes, row by row from the top, such as a [video frame's](video.md#extract_frame-videoframe-and-picture) `rgba()`. Throws an `image_error` for a size of 0 or less or the wrong number of bytes |
| `Image::can_read(extension)`, `Image::can_write(extension)` | Whether a format such as `"png"` or `".webp"` can be loaded or saved |

## Reading and writing pixels

| Method | Does |
|---|---|
| `width()`, `height()`, `is_empty()` | The size |
| `contains(x, y)` | Whether `(x, y)` is inside the image |
| `pixel(x, y)` | The color at `(x, y)`. Throws an `image_error` outside the image |
| `to_rgba()` | Every pixel as RGBA bytes, the way `from_rgba` takes them |
| `set_pixel(x, y, color)` | Changes one pixel. Throws an `image_error` outside the image |
| `fill(color)` | Sets every pixel |
| `fill_rect(x, y, width, height, color)` | Sets a rectangle; the parts outside the image are skipped |
| `draw(other, x = 0, y = 0)` | Paints `other` on top, with its top-left corner at `(x, y)`, blending by alpha |
| `save(path)`, `save(path, quality)` | Writes the image. The format comes from the extension (`.png`, `.jpg`, `.bmp`, `.webp`, `.qoi` and the rest); `quality` (default 90) is for lossy formats. Throws an `image_error` when it can't be written |

## New images from old ones

These leave the image alone and give back a new one, so they can be chained: `img.cropped(0, 0, 32, 32).flipped_horizontally().blurred(2)`.

| Method | Gives |
|---|---|
| `resized(width, height)` | Stretched to a new size |
| `scaled(factor)` | Both sides multiplied by `factor` |
| `cropped(x, y, width, height)` | A rectangle cut out; the parts outside the image are left off |
| `flipped_horizontally()`, `flipped_vertically()` | Mirrored |
| `rotated(quarter_turns)`, `rotated_right()`, `rotated_left()` | Turned clockwise by 90-degree steps |
| `grayscale(amount = 1.0)` | Drained of color; `amount` from 0.0 (unchanged) to 1.0 (fully gray) |
| `sepia(amount = 1.0)` | A sepia tone, with the same kind of `amount` |
| `inverted()` | Every channel flipped |
| `blurred(radius)` | A box blur |
| `brightened(amount)` | `amount` (from -255 to 255) added to each channel |
| `with_contrast(factor)` | Contrast scaled by `factor`, from 0.0 (flat gray) to 1.0 (unchanged) |
| `with_saturation(amount)` | Saturation scaled by `amount`, from 0.0 to 1.0 |
| `hue_rotated(degrees)` | Every hue turned |
| `with_opacity(amount)` | Alpha scaled by `amount`, from 0.0 to 1.0 |
| `replace_color(from, to)` | Every pixel that is exactly `from` changed to `to` |

## Errors

`make`, `load`, `save`, `pixel`, `set_pixel`, `resized`, `scaled` and `cropped` throw a `std::errors::image_error` when they can't do what was asked. Its `what()` (or its `message` field) says why:

```walnut
import module.images
import module.io

function main() -> int {
    try {
        std::images::Image: img = std::images::Image::load("no-such-file.png");
    } catch (const std::errors::image_error&: e) {
        std::io::println("problem: ", e.what());
    }
    return 0;
} end function main
```

This prints `problem: can't load 'no-such-file.png': ` followed by the reason the file couldn't be read.

## Reference

Every public name in `images`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::image_error` (class)

Thrown when a file can't be read or written, or a pixel is outside the image.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `image_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::images::Image` (class)

A picture held in memory as RGBA pixels. Loads from and saves to PNG, JPEG, BMP, GIF, WebP, TGA, QOI, ICO, PNM and more.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Image(...)` | `()`<br>`(unsigned long int: w, unsigned long int: h, unsigned long int: rgba)` | — | An empty image, or `w` × `h` filled with a packed RGBA color |
| `make` (static) | `(unsigned long int: w, unsigned long int: h, const Color&: fill = std::colors::predefined::transparent)` | `Image` | A `w` × `h` image filled with `fill`, transparent by default. Throws an `image_error` for a size of 0 |
| `from_rgba` (static) | `(unsigned long int: w, unsigned long int: h, const std::collections::Vector<std::hardware_uint8>&: pixels)` | `Image` | An image from RGBA bytes, 4 per pixel, row by row from the top. Throws an `image_error` for the wrong number of bytes |
| `to_rgba` | `()` | `std::collections::Vector<std::hardware_uint8>` | The pixels as RGBA bytes, 4 per pixel, row by row from the top |
| `load` (static) | `(const string&: path)` | `Image` | Reads an image file, choosing the format from its contents. Throws an `image_error` when it can't |
| `can_read` (static) | `(const string&: extension)` | `bool` | Whether files with that extension can be loaded |
| `can_write` (static) | `(const string&: extension)` | `bool` | Whether files with that extension can be saved |
| `width` | `()` | `unsigned long int` | The width in pixels |
| `height` | `()` | `unsigned long int` | The height in pixels |
| `contains` | `(unsigned long int: x, unsigned long int: y)` | `bool` | Whether (x, y) is inside the image |
| `is_empty` | `()` | `bool` | True when it has no pixels |
| `save` | `(const string&: path, unsigned long int: quality = 90)` | `void` | Writes the image, choosing the format from the extension. `quality` is for lossy formats such as JPEG and WebP. Throws an `image_error` when it can't be written |
| `pixel` | `(unsigned long int: x, unsigned long int: y)` | `Color` | The color at (x, y). Throws an `image_error` outside the image |
| `set_pixel` | `(unsigned long int: x, unsigned long int: y, const Color&: c)` | `void` | Sets the color at (x, y). Throws an `image_error` outside the image |
| `fill` | `(const Color&: c)` | `void` | Sets every pixel to `c` |
| `fill_rect` | `(long int: x, long int: y, unsigned long int: w, unsigned long int: h, const Color&: c)` | `void` | Fills a rectangle, clipped to the image |
| `draw` | `(const Image&: other)`<br>`(const Image&: other, long int: x, long int: y)` | `void` | Draws `other` on top at (x, y), or at the corner, blending by its transparency |
| `resized` | `(unsigned long int: w, unsigned long int: h)` | `Image` | A copy scaled to exactly `w` × `h` |
| `scaled` | `(float: factor)` | `Image` | A copy scaled by `factor` in both directions |
| `cropped` | `(unsigned long int: x, unsigned long int: y, unsigned long int: w, unsigned long int: h)` | `Image` | The `w` × `h` part starting at (x, y), leaving off what falls outside the image |
| `flipped_horizontally` | `()` | `Image` | A mirror image, left to right |
| `flipped_vertically` | `()` | `Image` | A copy turned upside down |
| `rotated` | `(long int: quarter_turns)` | `Image` | A copy turned by `quarter_turns` quarter turns clockwise (negative is counterclockwise) |
| `rotated_left` | `()` | `Image` | A copy turned a quarter turn counterclockwise |
| `rotated_right` | `()` | `Image` | A copy turned a quarter turn clockwise |
| `grayscale` | `(float: amount = 1.0)` | `Image` | A copy with the color taken out, `amount` from 0 (none) to 1 (fully gray) |
| `inverted` | `()` | `Image` | A copy with every color inverted |
| `sepia` | `(float: amount = 1.0)` | `Image` | A copy with a sepia tone, `amount` from 0 to 1 |
| `blurred` | `(unsigned long int: radius)` | `Image` | A copy with a box blur over `radius` pixels |
| `brightened` | `(long int: amount)` | `Image` | A copy with `amount` (-255 to 255) added to each color channel |
| `with_contrast` | `(float: factor)` | `Image` | A copy with the contrast scaled by `factor`, 0 giving flat gray and 1 no change |
| `with_saturation` | `(float: amount)` | `Image` | A copy with the saturation scaled by `amount`, 0 to 1 |
| `hue_rotated` | `(float: degrees)` | `Image` | A copy with every hue turned by `degrees` |
| `with_opacity` | `(float: amount)` | `Image` | A copy with every pixel's alpha multiplied by `amount` |
| `replace_color` | `(const Color&: old_color, const Color&: new_color)` | `Image` | A copy with every pixel of `old_color` changed to `new_color` |
