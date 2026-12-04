# game

`game` has `Game`, a ready-made main loop: it opens a [window](windows.md), starts a [renderer](graphics.md), and then each frame handles events, calls your update with the time since the last frame, clears the screen, calls your draw, and shows the result. It also keeps the frame rate and other timing numbers. Alongside it are `Assets`, which loads and caches images, textures and text files (and reloads them when they change on disk), and `Scene`, a 2D scene graph of nodes that move, rotate and scale with their parents.

```walnut
import module.game
```

Everything is in the namespace `std::game`. Importing it also imports `windows`, `graphics`, `input` and `colors`.

## A first example

```walnut
import module.game
import module.io

using std::game::Game;
using std::input::Key;

function main() -> int {
    Game: game = Game("Bouncing", 400, 300);
    game.clear_color = std::colors::predefined::dark_slate_gray;
    float: x = 50.0;
    float: speed = 120.0;
    game.run([&](float: dt) -> void {
        x = x + speed * dt;
        if (x > 380.0 || x < 20.0) then {
            speed = -speed;
        }
        if (game.window.key_pressed(Key::escape) || game.frame_count() >= 30) then {
            game.quit();
        }
    }, [&](std::graphics::Renderer&: r) -> void {
        r.fill_circle(x, 150.0, 20.0, std::colors::predefined::orange);
    });
    std::io::println("ran ", game.frame_count(), " frames");
    return 0;
} end function main
```

This prints `ran 30 frames`. Without the frame limit it would keep going until Escape is pressed or the window is closed.

## Making and running

| Written | Does |
|---|---|
| `Game(title, width, height)`, `Game(title, width, height, backend, vsync = false)` | Opens the window and starts the renderer. Throws a [`window_error`](windows.md#errors) or a [`graphics_error`](graphics.md#errors) when it can't |
| `run(update, draw)` | Runs the loop until the window closes or `quit()` is called. `update` takes the seconds since the last frame (a `float`); `draw` takes the `Renderer&` |
| `run(update, draw, on_event)` | The same, also calling `on_event` with each `WindowEvent` before the update |
| `quit()` | Ends the loop. Called from `update`, it stops before that frame is drawn |
| `is_running()` | Whether the loop is going |

The window and renderer are the fields `window` and `renderer`, so input is read with `game.window.key_down(...)` and the like. The other fields are:

- `clear_color`, which the screen is cleared to each frame (black by default).
- `auto_clear`, which can be set to `false` to skip the clearing.
- `max_fps`, which caps the frame rate. It's 0 by default, meaning no cap: with vsync off (the default) the game draws as many frames as it can, and with vsync on it waits for the display.

## Timing

| Method | Gives |
|---|---|
| `delta_seconds()` | The time the last frame took; it never goes above 0.25, so a pause doesn't make things jump |
| `fps()`, `fps_average()` | Frames per second, for the last frame and smoothed |
| `elapsed_seconds()` | The total time the loop has run |
| `frame_count()` | How many frames have been drawn |
| `width()`, `height()` | The window size |

## Assets

`Assets` finds files by name in a list of folders, loads each one once, and hands back the cached copy after that.

```walnut
import module.game
import module.io

function main() -> int {
    std::game::Assets: assets;
    std::images::Image::make(8, 8, std::colors::predefined::red).save("red.png");
    assets.add_folder(".");
    std::graphics::Texture: t = assets.texture("red.png");
    std::io::println(t.width(), " ", assets.loaded("red.png"), " ", assets.image_count());
    return 0;
} end function main
```

This prints `8 1 1`. (The example saves its own image first, so there is something to load.)

| Method | Does |
|---|---|
| `add_folder(folder, search_first = false)`, `clear_folders()` | Where names are looked up. By default these are searched: the folders in the `FIZMO_ASSET_PATH` environment variable, then `assets` and the program's own folder, then `assets` and the current folder |
| `image(name)`, `texture(name, filter = Filter::nearest, wrap = Wrap::clamp)` | Loads (or reuses) an image or a texture. Throws an [`image_error`](images.md#errors) when the file can't be read |
| `read_text(name)` | A text file's contents. Throws a `game_error` when it can't be read |
| `loaded(name)`, `unload(name)`, `clear()`, `collect()` | Checking and dropping cached files; `collect()` drops the ones nothing else is using |
| `image_count()`, `text_count()`, `image_bytes()`, `reload_count()` | Cache statistics |
| `enable_hot_reload()`, `check_reloads()`, `disable_hot_reload()` | Watches the loaded files; each `check_reloads()` call (once per frame) reloads the ones that changed |
| `last_error()` | Why the last load failed |

## Scene graph

A `Scene` is a tree of `Node`s. Each node has a position, rotation, scale, opacity, draw order and visibility, all relative to its parent, so moving a parent moves everything under it. Nodes can be groups, sprites, shapes or text.

```walnut
import module.game
import module.io

using std::game::Scene;
using std::game::Node;
using std::graphics::Paint;

function main() -> int {
    Scene: scene;
    Node: ship = scene.root().add_group("ship");
    ship.set_position(100.0, 50.0);
    Node: body = ship.add_rect(40.0, 20.0, Paint::fill(std::colors::predefined::silver), "body");
    body.set_position(10.0, 5.0);
    ship.move(5.0, 0.0);
    std::io::println(body.world_x(), ", ", body.world_y(), " ", scene.root().find("body").name());
    return 0;
} end function main
```

This prints `115, 55 body`. Each frame, call `scene.update(dt)` and then `scene.draw(renderer)`, or `scene.draw(renderer, camera)` to view it through a `std::graphics::Camera`.

| Method | Does |
|---|---|
| `scene.root()` | The top node |
| `add_group(name = "")`, `add_sprite(texture, name = "")`, `add_rect(w, h, paint, name = "")`, `add_rounded_rect(w, h, radius, paint, name = "")`, `add_ellipse(w, h, paint, name = "")`, `add_path(path, paint, name = "")`, `add_text(text, style, name = "")` | Adds a child node and gives it back |
| `set_position`, `move`, `x`, `y`, `set_rotation`, `rotate`, `rotation`, `set_scale`, `scale_x`, `scale_y`, `set_origin` | Placement, relative to the parent |
| `world_x()`, `world_y()`, `world_rotation()` | Placement on screen, after all the parents |
| `set_z_order`, `set_visible`, `set_active`, `set_opacity` and their getters | Draw order, hiding, pausing and fading; they apply to the children too |
| `name`, `set_name`, `find(name)`, `child(index)`, `child_count()`, `parent()` | Finding nodes |
| `reparent(new_parent)`, `remove()`, `valid()` | Moving and deleting nodes; after `remove()`, the node and its children are no longer `valid()` |
| `hit(x, y)`, `scene.pick(x, y)` | Hit testing, in world and screen coordinates |
| `sprite()`, `set_sprite(sprite)` | The [`Sprite`](graphics.md#images-textures-and-sprites) of a sprite node |
| `set_paint(paint)`, `set_size(w, h)` | A shape node's look |
| `set_text(text)`, `text_value()`, `set_style(style)` | A text node's text and [`TextStyle`](typography.md) |

## Reference

Every public name in `game`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::game_error` (class)

Thrown when an asset text file can't be read.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `game_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::game::Assets` (class)

Finds files by name in a list of folders, loads each one once and hands back the cached copy, with optional hot reloading.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Assets(...)` | `()` | — | An asset loader with the default folders |
| `add_folder` | `(const string&: folder, bool: search_first = false)` | `void` | Adds a folder to look names up in, at the end or, with `search_first`, at the front |
| `clear_folders` | `()` | `void` | Forgets every folder, including the defaults |
| `image` | `(const string&: name)` | `Image` | Loads an image by name, or reuses the cached one. Throws an `image_error` when it can't be read |
| `texture` | `(const string&: name, Filter: filter = Filter::nearest, Wrap: wrap = Wrap::clamp)` | `Texture` | Loads a texture by name, or reuses the cached one |
| `read_text` | `(const string&: name)` | `string` | A text file's contents. Throws a `game_error` when it can't be read |
| `loaded` | `(const string&: name)` | `bool` | Whether `name` is in the cache |
| `unload` | `(const string&: name)` | `bool` | Drops `name` from the cache. Gives whether it was there |
| `collect` | `()` | `unsigned long int` | Drops the cached files nothing else is using, and gives how many |
| `clear` | `()` | `void` | Drops every cached file |
| `last_error` | `()` | `string` | Why the last load failed |
| `enable_hot_reload` | `()` | `void` | Starts watching the loaded files for changes |
| `disable_hot_reload` | `()` | `void` | Stops watching |
| `check_reloads` | `()` | `unsigned long int` | Reloads the watched files that changed, and gives how many. Call it once a frame |
| `image_count` | `()` | `unsigned long int` | How many images are cached |
| `text_count` | `()` | `unsigned long int` | How many text files are cached |
| `image_bytes` | `()` | `unsigned long int` | How much memory the cached images use |
| `reload_count` | `()` | `unsigned long int` | How many reloads have happened |

### `std::game::Node` (class)

A node of a `Scene`: a group, sprite, shape or text with a position, rotation, scale, opacity, draw order and visibility relative to its parent. It's a handle, so copies refer to the same node.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Node(...)` | `()` | — | A node that refers to nothing (`valid()` is false) |
| `valid` | `()` | `bool` | Whether it refers to a node that still exists |
| `add_group` | `(const string&: name = "")` | `Node` | Adds an empty child that only groups others, and gives it back |
| `add_sprite` | `(const Texture&: texture, const string&: name = "")` | `Node` | Adds a child that draws `texture` |
| `add_rect` | `(float: w, float: h, const Paint&: paint, const string&: name = "")` | `Node` | Adds a `w` × `h` rectangle child |
| `add_rounded_rect` | `(float: w, float: h, float: radius, const Paint&: paint, const string&: name = "")` | `Node` | Adds a rectangle child with rounded corners |
| `add_ellipse` | `(float: w, float: h, const Paint&: paint, const string&: name = "")` | `Node` | Adds an ellipse child that fits `w` × `h` |
| `add_path` | `(const Path&: path, const Paint&: paint, const string&: name = "")` | `Node` | Adds a child that draws `path` |
| `add_text` | `(const string&: s, const TextStyle&: style, const string&: name = "")` | `Node` | Adds a child that draws text |
| `name` | `()` | `string` | The node's name |
| `set_name` | `(const string&: n)` | `void` | Changes its name |
| `x` | `()` | `float` | The x position relative to the parent |
| `y` | `()` | `float` | The y position relative to the parent |
| `set_position` | `(float: x, float: y)` | `void` | Moves it to (x, y) relative to the parent |
| `move` | `(float: dx, float: dy)` | `void` | Moves it by (dx, dy) |
| `rotation` | `()` | `float` | The rotation in degrees, relative to the parent |
| `set_rotation` | `(float: degrees)` | `void` | Sets the rotation in degrees |
| `rotate` | `(float: degrees)` | `void` | Turns it by `degrees` |
| `scale_x` | `()` | `float` | The horizontal scale |
| `scale_y` | `()` | `float` | The vertical scale |
| `set_scale` | `(float: sx, float: sy)`<br>`(float: s)` | `void` | Sets the scale, for each direction or both |
| `set_origin` | `(float: ox, float: oy)` | `void` | The point it rotates and scales around, in its own coordinates |
| `z_order` | `()` | `long int` | The draw order among its siblings; higher draws later |
| `set_z_order` | `(long int: z)` | `void` | Sets the draw order |
| `visible` | `()` | `bool` | Whether it's drawn |
| `set_visible` | `(bool: on)` | `void` | Shows or hides it and its children |
| `active` | `()` | `bool` | Whether it's updated |
| `set_active` | `(bool: on)` | `void` | Pauses or resumes it and its children |
| `opacity` | `()` | `float` | How opaque it is, 0 to 1 |
| `set_opacity` | `(float: opacity)` | `void` | Fades it and its children |
| `world_x` | `()` | `float` | The x position on screen, after all its parents |
| `world_y` | `()` | `float` | The y position on screen, after all its parents |
| `world_rotation` | `()` | `float` | The rotation on screen, after all its parents |
| `hit` | `(float: wx, float: wy)` | `bool` | Whether the world point (wx, wy) is inside it |
| `child_count` | `()` | `unsigned long int` | How many children it has |
| `child` | `(unsigned long int: index)` | `Node` | Child `index` |
| `parent` | `()` | `Node` | Its parent, or an invalid node for the root |
| `find` | `(const string&: name)` | `Node` | The first node below it with that name, or an invalid node |
| `reparent` | `(const Node&: new_parent)` | `bool` | Moves it under `new_parent`, keeping its children. Gives whether it could |
| `remove` | `()` | `void` | Deletes it and its children |
| `sprite` | `()` | `Sprite` | The `Sprite` of a sprite node |
| `set_sprite` | `(const Sprite&: s)` | `void` | Replaces a sprite node's `Sprite` |
| `set_paint` | `(const Paint&: p)` | `void` | Changes a shape node's paint |
| `set_size` | `(float: w, float: h)` | `void` | Changes a shape node's size |
| `set_text` | `(const string&: s)` | `void` | Changes a text node's text |
| `set_style` | `(const TextStyle&: style)` | `void` | Changes a text node's style |
| `text_value` | `()` | `string` | A text node's text |

### `std::game::Scene` (class)

A 2D scene graph: a tree of nodes drawn in order.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Scene(...)` | `()` | — | An empty scene |
| `root` | `()` | `Node` | The top node |
| `update` | `(float: dt)` | `void` | Moves the scene on by `dt` seconds. Call once a frame |
| `draw` | `(Renderer&: renderer)`<br>`(Renderer&: renderer, const Camera&: camera)` | `void` | Draws every visible node, optionally through a `Camera` |
| `pick` | `(float: x, float: y)` | `Node` | The topmost node at screen point (x, y), or an invalid node |

### `std::game::Game` (class)

A ready-made main loop that opens a window and renderer, then each frame handles events, calls your update, clears, calls your draw and shows the result.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `window` (field) | | `Window` | The window, for reading input such as `game.window.key_down(...)` |
| `renderer` (field) | | `Renderer` | The renderer |
| `clear_color` (field) | | `Color` | The color the screen is cleared to each frame |
| `auto_clear` (field) | | `bool` | Set to `false` to skip clearing each frame |
| `max_fps` (field) | | `float` | A cap on the frame rate, 0 for none |
| `Game(...)` | `(const string&: title, unsigned long int: width, unsigned long int: height, Backend: backend = Backend::best, bool: vsync = false)` | — | Opens the window and starts the renderer. Throws a `window_error` or `graphics_error` when it can't |
| `quit` | `()` | `void` | Ends the loop. Called from `update`, it stops before that frame is drawn |
| `is_running` | `()` | `bool` | Whether the loop is going |
| `delta_seconds` | `()` | `float` | The time the last frame took, never above 0.25 so a pause doesn't make things jump |
| `fps` | `()` | `float` | Frames per second for the last frame |
| `fps_average` | `()` | `float` | Frames per second, smoothed |
| `elapsed_seconds` | `()` | `float` | The total time the loop has run |
| `frame_count` | `()` | `unsigned long int` | How many frames have been drawn |
| `width` | `()` | `unsigned long int` | The window's width |
| `height` | `()` | `unsigned long int` | The window's height |
| `run<Update, Draw, OnEvent>` | `(Update: update, Draw: draw, OnEvent: on_event)`<br>`(Update: update, Draw: draw)` | `void` | Runs the loop until the window closes or `quit()` is called. `update` gets the seconds since the last frame, `draw` the renderer, and `on_event` each `WindowEvent` |
