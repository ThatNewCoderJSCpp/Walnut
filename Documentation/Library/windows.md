# windows

`windows` opens desktop windows and reads what happens in them: mouse, keyboard, touch, pen, gamepads, dropped files, resizing and closing. It also has the screens attached to the computer (`monitors`) and the system's message boxes and file pickers (`dialogs`). Drawing into a window is the job of the [`graphics`](graphics.md) module. It's Fizmo's `fizmo::windows`, and works on Windows and Linux (X11).

```walnut
import module.windows
```

Everything is in the namespace `std::windows`. Keys and mouse buttons are named in [`std::input`](input.md), and colors are [`std::colors::Color`](colors.md).

## A first example

```walnut
import module.windows
import module.input
import module.io

using std::windows::Window;
using std::windows::WindowEvent;
using std::windows::EventType;
using std::input::Key;

function main() -> int {
    Window: win = Window::open("Hello", 640, 480);
    long int: frames = 0;
    while (win.poll() && frames < 3) {
        WindowEvent: e;
        while (win.next_event(e)) {
            if (e.type == EventType::key_press && e.key == Key::escape) then {
                win.close();
            }
        }
        frames = frames + 1;
    }
    std::io::println(win.title(), " ", win.width(), "x", win.height());
    return 0;
} end function main
```

This prints `Hello 640x480`. A real program loops until `poll()` gives `false`, which happens when the user closes the window or the program calls `close()`.

## Opening and closing

| Written | Does |
|---|---|
| `Window::open(title, width, height)`, `Window::open(title, width, height, background)` | Opens a window. Throws a [`window_error`](#errors) when it can't, for example when there is no display |
| `poll()` | Handles everything the system has sent the window since the last call, queues the events, and updates the input state. Gives `false` once the window is closed. Call it once per frame |
| `is_open()` | Whether the window is still open |
| `close()` | Closes the window. Any renderer drawing into it stops |

## Events

Each `poll()` queues what happened as `WindowEvent`s:

| Method | Does |
|---|---|
| `next_event(event)` | Moves the oldest queued event into `event` and gives `true`, or gives `false` when the queue is empty |
| `events()` | All queued events, as a `std::collections::Vector<WindowEvent>`, emptying the queue |
| `clear_events()` | Throws the queued events away |

`WindowEvent` is a struct. Its `type` is an `EventType`: `mouse_move`, `mouse_click`, `mouse_release`, `mouse_scroll`, `mouse_double_click`, `key_press`, `key_release`, `text_input`, `text_editing`, `window_resize`, `window_close`, `window_focus`, `window_blur`, `window_expose`, `window_move`, `window_minimize`, `window_maximize`, `window_restore`, `dpi_changed`, `monitors_changed`, `touch_down`, `touch_move`, `touch_up`, `touch_cancel`, `pen_down`, `pen_move`, `pen_up`, `gesture`, `files_dropped`, `drag_enter`, `drag_over`, `drag_leave`, `gamepad_connected`, `gamepad_disconnected`, `gamepad_button_down`, `gamepad_button_up` or `gamepad_axis_motion`.

| Field | Holds |
|---|---|
| `x`, `y` | The pointer position; for `window_resize`, the new width and height (`width()` and `height()` read them too) |
| `dx`, `dy` | How far the mouse moved since the last `mouse_move` |
| `precise_x`, `precise_y` | The pointer position with fractions, for pens and touch |
| `button` | The `MouseButton` for clicks |
| `key`, `logical_key`, `key_name` | For key events: the physical key, the key the keyboard layout makes it, and its name |
| `physical_key` | The physical key again (the same as `key`), named to match `logical_key` |
| `scancode` | The platform's raw scancode |
| `modifiers` | The `Modifiers` held at the time |
| `repeat_press` | Whether a `key_press` came from holding the key down |
| `text_value` | The characters typed, for `text_input` |
| `scroll_x`, `scroll_y` | Scroll amounts, for `mouse_scroll` |
| `pointer`, `pointer_id`, `pressure` | Which kind of pointer, which finger or pen, and how hard it presses |
| `window_x`, `window_y`, `dpi_scale` | For `window_move` and `dpi_changed` |
| `paths` | The files, for `files_dropped` (call `set_drop_enabled(true)` first) |
| `gamepad`, `gamepad_button`, `gamepad_axis`, `axis_value` | For gamepad events |

`is_key(key)`, `is_mouse()` and `is_keyboard()` are shortcuts for checking the type. `is_key(key)` checks the physical key, as it always has.

For key events there are also:

| Method | Gives |
|---|---|
| `is_physical_key(key)` | Whether this is that key by position, whatever the layout |
| `is_logical_key(key)` | Whether the layout makes it that key |
| `is_either_key(key)` | Either of those |
| `is_key(key, kind)` | One of the three, picked by a `KeyKind`: `KeyKind::physical`, `KeyKind::logical` or `KeyKind::either` |
| `key_of(kind)` | The physical or logical key (`either` gives the logical key when there is one) |
| `physical_name()`, `logical_name()` | The names of the two keys |
| `is_key_event()` | Whether this is a `key_press` or `key_release` |

On an AZERTY keyboard, the key to the right of Tab is `Key::q` physically and `Key::a` logically, so `is_physical_key(Key::q)` and `is_logical_key(Key::a)` are both true for it. Use physical keys for movement (WASD stays in the same place) and logical keys for shortcuts (Ctrl+Z is undo on every layout).

## Input state

Besides events, a window keeps track of what is held down, which is usually easier for games. "Pressed" and "released" mean since the last `poll()`.

| Method | Gives |
|---|---|
| `key_down(key)`, `key_pressed(key)`, `key_released(key)`, `key_double_pressed(key)` | The state of a physical key |
| `key_held_for(key)` | How many seconds the key has been held, or 0 |
| `physical_key_down(key)`, `physical_key_pressed(key)`, `physical_key_released(key)`, `physical_key_double_pressed(key)`, `physical_key_held_for(key)` | The same as the ones above, named to say it |
| `logical_key_down(key)`, `logical_key_pressed(key)`, `logical_key_released(key)`, `logical_key_double_pressed(key)`, `logical_key_held_for(key)` | The same, by the key the layout makes |
| `key_down(key, kind)`, `key_pressed(key, kind)`, `key_released(key, kind)`, `key_double_pressed(key, kind)`, `key_held_for(key, kind)` | Either kind, picked by a `KeyKind`; `KeyKind::either` is true when the physical or the logical key is |
| `modifiers()` | The `Modifiers` held now |
| `mouse_x()`, `mouse_y()`, `mouse_dx()`, `mouse_dy()` | The mouse position, and how far it moved this frame |
| `mouse_down(button)`, `mouse_pressed(button)`, `mouse_released(button)`, `mouse_double_clicked(button)` | Mouse buttons; the button defaults to `MouseButton::left` |
| `scroll_x()`, `scroll_y()` | Scrolling this frame |
| `typed_text()` | The characters typed this frame |

## Gamepads

A window reads the gamepads connected to the computer, updating them on each `poll()`. Connecting and disconnecting, button presses and stick movement also arrive as `gamepad_*` events.

| Method | Gives |
|---|---|
| `gamepad_count()`, `has_gamepad()` | How many are connected |
| `gamepads()` | The connected ones, as a `Vector<Gamepad>` |
| `primary_gamepad()` | The first connected one. Throws a `window_error` when there is none |
| `gamepad(slot)` | The gamepad in a slot, connected or not |
| `any_gamepad_button(button)` | Whether any connected gamepad holds the button |
| `add_gamepad_mappings(text)`, `load_gamepad_mappings(path)` | Adds controller layouts in the SDL `gamecontrollerdb.txt` format |

A `Gamepad` has these methods. Buttons and axes are named in [`std::input`](input.md#gamepads).

- **Buttons:** `button(b)`, `pressed(b)` and `released(b)`, where pressed and released mean since the last `poll()`.
- **Sticks and triggers:** `axis(a)` gives -1.0 to 1.0 for sticks and 0.0 to 1.0 for triggers, with a dead zone; `raw_axis(a)` is without it. `set_deadzones(stick, trigger)` changes the dead zones.
- **Rumble:** `has_rumble()`, `rumble(low, high, milliseconds)` and `stop_rumble()`.
- **Details:** `connected()`, `mapped()`, `name()`, `guid()` and `slot()`.

## Changing the window

| Method | Does |
|---|---|
| `title()`, `set_title(text)` | The title bar text |
| `width()`, `height()`, `set_size(width, height)`, `set_min_size(width, height)`, `set_resizable(on)` | The size of the drawing area |
| `x()`, `y()`, `set_position(x, y)` | Where the window is on the screen |
| `minimize()`, `maximize()`, `restore()`, `focus()` | The usual window actions |
| `set_mode(mode, monitor = -1)`, `mode()` | `WindowMode::windowed`, `borderless` or `fullscreen`, on a monitor (`-1` is the one it's on) |
| `set_fullscreen(on)`, `fullscreen()`, `set_borderless(on)` | Shortcuts for the modes |
| `background()`, `set_background(color)` | The color shown before anything is drawn |
| `dpi_scale()`, `monitor_index()` | The display scale (1.0 is 96 DPI) and which monitor the window is on |
| `set_cursor(cursor)` | A system `Cursor`: `arrow`, `ibeam`, `hand`, `crosshair`, `wait`, `progress`, `not_allowed`, `move`, `resize_horizontal`, `resize_vertical`, `resize_nwse`, `resize_nesw` or `help` |
| `set_cursor(image, hot_x = 0, hot_y = 0)` | A cursor drawn from a [`std::images::Image`](images.md) |
| `set_cursor_visible(on)`, `set_cursor_locked(on)`, `set_relative_mouse(on)` | Hiding the cursor, keeping it inside the window, and raw mouse movement for camera controls |
| `clipboard()`, `set_clipboard(text)` | The system clipboard |
| `set_drop_enabled(on)` | Lets files be dropped on the window |
| `start_text_input()`, `stop_text_input()`, `text_input_active()` | Turns on text entry (and the input method editor for languages that need one) |

## Monitors

`std::windows::monitors()` gives a `Vector<Monitor>` of the attached screens, and `std::windows::primary_monitor()` the main one. A `Monitor` has the fields `name`, `x`, `y`, `width`, `height`, the usable area without task bars (`work_x`, `work_y`, `work_width`, `work_height`), `refresh_rate`, `scale`, `dpi` and `primary`.

## Dialogs

`std::windows::dialogs` shows the system's message boxes and file pickers. A picker gives an `Optional<string>` that is empty when the user cancels (see [`optional`](optional.md)).

| Function | Does |
|---|---|
| `message_box(title, message, buttons = Buttons::ok, icon = Icon::info)` | Shows a message and gives the button chosen, as an `Answer` (`ok`, `cancel`, `yes`, `no` or `retry`). `Buttons` is `ok`, `ok_cancel`, `yes_no`, `yes_no_cancel` or `retry_cancel`; `Icon` is `info`, `warning`, `error` or `question` |
| `show_info(title, message)`, `show_warning(...)`, `show_error(...)` | A message with an OK button |
| `ask_yes_no(title, message)` | `true` when the user picks Yes |
| `open_file(title = "", start = "", filters = ...)` | Picks a file to open |
| `open_files(...)` | Picks several; gives a `Vector<string>`, empty when cancelled |
| `save_file(title = "", start = "", name = "", filters = ...)` | Picks where to save |
| `select_folder(title = "", start = "")` | Picks a folder |
| `available()` | Whether file pickers work here (on Linux they need `zenity` or `kdialog`) |

`filters` is a `Vector<FileFilter>`; a `FileFilter` is a name and a list of patterns, such as `FileFilter("Images", "*.png;*.jpg")`.

## Errors

`Window::open` throws a `std::errors::window_error` when the window can't be made. Its `what()` (or its `message` field) says why.

## Reference

Every public name in `windows`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::window_error` (class)

Thrown when a window can't be opened or the system refuses a change.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `window_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::windows`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `monitors` | `()` | `std::collections::Vector<Monitor>` | Every screen attached to the computer |
| `primary_monitor` | `()` | `Monitor` | The main screen |

#### `EventType` (enum)

What a `WindowEvent` is about: mouse, key, text, window, touch, pen, gamepad or dropped files Values: `mouse_move`, `mouse_click`, `mouse_release`, `mouse_scroll`, `mouse_double_click`, `key_press`, `key_release`, `window_resize`, `window_close`, `window_focus`, `window_blur`, `window_expose`, `window_render_request`, `text_input`, `text_editing`, `touch_down`, `touch_move`, `touch_up`, `touch_cancel`, `pen_down`, `pen_move`, `pen_up`, `gesture`, `files_dropped`, `drag_enter`, `drag_over`, `drag_leave`, `window_move`, `window_minimize`, `window_maximize`, `window_restore`, `dpi_changed`, `monitors_changed`, `gamepad_connected`, `gamepad_disconnected`, `gamepad_button_down`, `gamepad_button_up`, `gamepad_axis_motion`, `no_event`.

#### `Cursor` (enum)

The system's mouse cursors: arrow, text beam, hand and the rest Values: `arrow`, `ibeam`, `hand`, `crosshair`, `wait`, `progress`, `not_allowed`, `move`, `resize_horizontal`, `resize_vertical`, `resize_nwse`, `resize_nesw`, `help`.

#### `WindowMode` (enum)

`windowed`, `borderless` or `fullscreen` Values: `windowed`, `borderless`, `fullscreen`.

### `std::windows::WindowEvent` (struct)

One thing that happened in a window, queued by `poll()`. Which fields matter depends on `type`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `type` (field) | | `EventType` | What happened |
| `x` (field) | | `long int` | The pointer's x in the window, or the new width for a resize |
| `y` (field) | | `long int` | The pointer's y, or the new height for a resize |
| `dx` (field) | | `long int` | How far the pointer moved in x |
| `dy` (field) | | `long int` | How far the pointer moved in y |
| `button` (field) | | `MouseButton` | The mouse button |
| `key` (field) | | `Key` | The physical key |
| `logical_key` (field) | | `Key` | The key the layout makes it |
| `physical_key` (field) | | `Key` | The physical key |
| `scancode` (field) | | `unsigned long int` | The system's code for the key |
| `key_name` (field) | | `string` | The key's name |
| `modifiers` (field) | | `Modifiers` | The modifier keys held |
| `repeat_press` (field) | | `bool` | Whether the key press is a repeat from holding it down |
| `text_value` (field) | | `string` | The characters typed, for `text_input` |
| `scroll_x` (field) | | `float` | How far it scrolled sideways |
| `scroll_y` (field) | | `float` | How far it scrolled up or down |
| `precise_x` (field) | | `float` | The pointer's x with fractions, for pens and touch |
| `precise_y` (field) | | `float` | The pointer's y with fractions |
| `pointer` (field) | | `PointerType` | What the pointer is: mouse, touch or pen |
| `pointer_id` (field) | | `unsigned long int` | Which finger or pen, for touch |
| `pressure` (field) | | `float` | How hard a pen or finger presses, 0 to 1 |
| `window_x` (field) | | `long int` | The window's new x, for a move |
| `window_y` (field) | | `long int` | The window's new y, for a move |
| `dpi_scale` (field) | | `float` | The new scale, when it changes |
| `gamepad` (field) | | `unsigned long int` | Which gamepad, or `std::npos` |
| `gamepad_button` (field) | | `unsigned long int` | Which gamepad button |
| `gamepad_axis` (field) | | `unsigned long int` | Which gamepad axis |
| `axis_value` (field) | | `float` | The axis's new value |
| `paths` (field) | | `std::collections::Vector<string>` | The files dropped, for `files_dropped` |
| `WindowEvent(...)` | `()` | — | An empty event |
| `width` | `()` | `unsigned long int` | The new width, for a resize |
| `height` | `()` | `unsigned long int` | The new height, for a resize |
| `is_key` | `(Key: k)`<br>`(Key: k, KeyKind: kind)` | `bool` | Whether it's about key `k`, physical by default |
| `is_key_event` | `()` | `bool` | Whether it's a key press or release |
| `is_physical_key` | `(Key: k)` | `bool` | Whether it's about the physical key `k` |
| `is_logical_key` | `(Key: k)` | `bool` | Whether it's about the logical key `k` |
| `is_either_key` | `(Key: k)` | `bool` | Whether the physical or logical key is `k` |
| `key_of` | `(KeyKind: kind)` | `Key` | The physical or logical key |
| `physical_name` | `()` | `string` | The physical key's name |
| `logical_name` | `()` | `string` | The logical key's name |
| `is_mouse` | `()` | `bool` | Whether it's a mouse event |
| `is_keyboard` | `()` | `bool` | Whether it's a keyboard event |
| `to_string` | `()` | `string` | The event as text |

### `std::windows::Monitor` (struct)

A screen: where it is, its size and work area, refresh rate and scale.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `name` (field) | | `string` | The screen's name |
| `x` (field) | | `long int` | Its left edge on the desktop |
| `y` (field) | | `long int` | Its top edge on the desktop |
| `width` (field) | | `unsigned long int` | Its width in pixels |
| `height` (field) | | `unsigned long int` | Its height in pixels |
| `work_x` (field) | | `long int` | The work area's left edge, leaving out task bars |
| `work_y` (field) | | `long int` | The work area's top edge |
| `work_width` (field) | | `unsigned long int` | The work area's width |
| `work_height` (field) | | `unsigned long int` | The work area's height |
| `refresh_rate` (field) | | `float` | How many times a second it redraws |
| `scale` (field) | | `float` | The system's scale factor |
| `dpi` (field) | | `float` | Dots per inch |
| `primary` (field) | | `bool` | Whether it's the main screen |
| `Monitor(...)` | `()` | — | An empty monitor |
| `to_string` | `()` | `string` | The monitor as text |

### `std::windows::Gamepad` (class)

A game controller connected to the computer, updated on each `poll()`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Gamepad(...)` | `()` | — | No gamepad |
| `slot` | `()` | `unsigned long int` | Which slot it's in |
| `connected` | `()` | `bool` | Whether it's connected |
| `mapped` | `()` | `bool` | Whether its layout is known |
| `name` | `()` | `string` | The controller's name |
| `guid` | `()` | `string` | The controller's GUID |
| `set_deadzones` | `(float: stick, float: trigger)` | `void` | The dead zones for sticks and triggers |
| `has_rumble` | `()` | `bool` | Whether it can vibrate |
| `rumble` | `(float: low_frequency, float: high_frequency, unsigned long int: milliseconds)` | `bool` | Vibrates the low and high motors for that long; gives whether it could |
| `stop_rumble` | `()` | `bool` | Stops vibrating |
| `button` | `(GamepadButton: b)` | `bool` | Whether a button is held |
| `pressed` | `(GamepadButton: b)` | `bool` | Whether a button went down since the last `poll()` |
| `released` | `(GamepadButton: b)` | `bool` | Whether a button came up since the last `poll()` |
| `axis` | `(GamepadAxis: a)` | `float` | A stick from −1 to 1 or a trigger from 0 to 1, with the dead zone |
| `raw_axis` | `(GamepadAxis: a)` | `float` | The same without the dead zone |

### `std::windows::Window` (class)

A desktop window and its input: mouse, keyboard, touch, pen, gamepads and dropped files.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Window(...)` | `()`<br>`(const string&: title, unsigned long int: width, unsigned long int: height, unsigned long int: background)` | — | No window, or opens one |
| `open` (static) | `(const string&: title, unsigned long int: width, unsigned long int: height, const Color&: background = Color(0, 0, 0))` | `Window` | Opens a window of that size with a background color. Throws a `window_error` when it can't |
| `is_open` | `()` | `bool` | Whether the window is open |
| `poll` | `()` | `bool` | Handles what the system sent since the last call, queues events and updates the input state. Gives `false` once the window is closed. Call it once a frame |
| `close` | `()` | `void` | Closes the window |
| `clear_events` | `()` | `void` | Drops the queued events |
| `next_event` | `(WindowEvent&: event)` | `bool` | Takes the next queued event, giving `false` when there are none |
| `events` | `()` | `std::collections::Vector<WindowEvent>` | Takes every queued event |
| `width` | `()` | `unsigned long int` | The drawing area's width |
| `height` | `()` | `unsigned long int` | The drawing area's height |
| `title` | `()` | `string` | The title |
| `set_title` | `(const string&: title)` | `void` | Changes the title |
| `set_size` | `(unsigned long int: width, unsigned long int: height)` | `bool` | Resizes the drawing area; gives whether it could |
| `set_min_size` | `(unsigned long int: width, unsigned long int: height)` | `void` | The smallest the user can make it |
| `set_resizable` | `(bool: resizable)` | `void` | Sets whether the user can resize it |
| `set_position` | `(long int: x, long int: y)` | `bool` | Moves the window; gives whether it could |
| `x` | `()` | `long int` | The window's left edge |
| `y` | `()` | `long int` | The window's top edge |
| `minimize` | `()` | `void` | Minimizes it |
| `maximize` | `()` | `void` | Maximizes it |
| `restore` | `()` | `void` | Undoes minimizing or maximizing |
| `focus` | `()` | `void` | Brings it to the front |
| `set_fullscreen` | `(bool: on)` | `bool` | Switches fullscreen on or off |
| `fullscreen` | `()` | `bool` | Whether it's fullscreen |
| `set_borderless` | `(bool: on)` | `bool` | Switches borderless on or off |
| `dpi_scale` | `()` | `float` | The screen's scale factor |
| `monitor_index` | `()` | `unsigned long int` | Which monitor it's on |
| `set_cursor_visible` | `(bool: visible)` | `void` | Shows or hides the cursor |
| `cursor_visible` | `()` | `bool` | Whether the cursor is shown |
| `set_cursor_locked` | `(bool: locked)` | `bool` | Keeps the cursor inside the window |
| `cursor_locked` | `()` | `bool` | Whether the cursor is kept inside |
| `set_relative_mouse` | `(bool: on)` | `bool` | Raw mouse movement for camera controls |
| `clipboard` | `()` | `string` | The text on the clipboard |
| `set_clipboard` | `(const string&: text_value)` | `bool` | Puts text on the clipboard |
| `set_drop_enabled` | `(bool: on)` | `void` | Lets files be dropped on the window |
| `start_text_input` | `()` | `void` | Turns on text entry, with the input method editor where needed |
| `stop_text_input` | `()` | `void` | Turns off text entry |
| `text_input_active` | `()` | `bool` | Whether text entry is on |
| `typed_text` | `()` | `string` | The characters typed this frame |
| `mouse_x` | `()` | `long int` | The pointer's x in the window |
| `mouse_y` | `()` | `long int` | The pointer's y in the window |
| `mouse_dx` | `()` | `long int` | How far the mouse moved in x this frame |
| `mouse_dy` | `()` | `long int` | How far the mouse moved in y this frame |
| `scroll_x` | `()` | `float` | How far it scrolled sideways this frame |
| `scroll_y` | `()` | `float` | How far it scrolled this frame |
| `set_background` | `(const Color&: c)` | `void` | The color the window clears to |
| `background` | `()` | `Color` | The background color |
| `set_mode` | `(WindowMode: mode, unsigned long int: monitor = std::npos)` | `bool` | Windowed, borderless or fullscreen, on a monitor (`std::npos` is the one it's on) |
| `mode` | `()` | `WindowMode` | The current mode |
| `set_cursor` | `(Cursor: cursor)`<br>`(const Image&: img)`<br>`(const Image&: img, unsigned long int: hot_x, unsigned long int: hot_y)` | `bool` | A system cursor, or an image with a hot spot |
| `key_down` | `(Key: k)`<br>`(Key: k, KeyKind: kind)` | `bool` | Whether a key is held, physical by default |
| `key_pressed` | `(Key: k)`<br>`(Key: k, KeyKind: kind)` | `bool` | Whether a key went down since the last `poll()` |
| `key_released` | `(Key: k)`<br>`(Key: k, KeyKind: kind)` | `bool` | Whether a key came up since the last `poll()` |
| `key_double_pressed` | `(Key: k)`<br>`(Key: k, KeyKind: kind)` | `bool` | Whether a key was pressed twice quickly |
| `key_held_for` | `(Key: k)`<br>`(Key: k, KeyKind: kind)` | `float` | How many seconds a key has been held, or 0 |
| `logical_key_down` | `(Key: k)` | `bool` | `key_down` by the key the layout makes |
| `logical_key_pressed` | `(Key: k)` | `bool` | `key_pressed` by the key the layout makes |
| `logical_key_released` | `(Key: k)` | `bool` | `key_released` by the key the layout makes |
| `logical_key_double_pressed` | `(Key: k)` | `bool` | `key_double_pressed` by the key the layout makes |
| `logical_key_held_for` | `(Key: k)` | `float` | `key_held_for` by the key the layout makes |
| `physical_key_down` | `(Key: k)` | `bool` | `key_down` by physical key |
| `physical_key_pressed` | `(Key: k)` | `bool` | `key_pressed` by physical key |
| `physical_key_released` | `(Key: k)` | `bool` | `key_released` by physical key |
| `physical_key_double_pressed` | `(Key: k)` | `bool` | `key_double_pressed` by physical key |
| `physical_key_held_for` | `(Key: k)` | `float` | `key_held_for` by physical key |
| `modifiers` | `()` | `Modifiers` | The modifier keys held |
| `mouse_down` | `(MouseButton: b = MouseButton::left)` | `bool` | Whether a mouse button is held, left by default |
| `mouse_pressed` | `(MouseButton: b = MouseButton::left)` | `bool` | Whether a button went down since the last `poll()` |
| `mouse_released` | `(MouseButton: b = MouseButton::left)` | `bool` | Whether a button came up since the last `poll()` |
| `mouse_double_clicked` | `(MouseButton: b = MouseButton::left)` | `bool` | Whether a button was double-clicked |
| `gamepad_count` | `()` | `unsigned long int` | How many gamepads are connected |
| `gamepad` | `(unsigned long int: slot)` | `Gamepad` | The gamepad in a slot |
| `gamepads` | `()` | `std::collections::Vector<Gamepad>` | Every connected gamepad |
| `has_gamepad` | `()` | `bool` | Whether any is connected |
| `primary_gamepad` | `()` | `Gamepad` | The first connected gamepad |
| `any_gamepad_button` | `(GamepadButton: b)` | `bool` | Whether any gamepad has that button held |
| `add_gamepad_mappings` | `(const string&: mappings)` | `unsigned long int` | Adds controller layouts in SDL's `gamecontrollerdb.txt` format, giving how many |
| `load_gamepad_mappings` | `(const string&: path)` | `unsigned long int` | Loads controller layouts from a file, giving how many |

### `std::windows::dialogs`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `available` | `()` | `bool` | Whether the system has message boxes and file pickers |
| `message_box` | `(const string&: title, const string&: message, Buttons: buttons = Buttons::ok, Icon: icon = Icon::info)` | `Answer` | Shows a message and gives the button chosen |
| `show_info` | `(const string&: title, const string&: message)` | `void` | Shows an information message |
| `show_warning` | `(const string&: title, const string&: message)` | `void` | Shows a warning |
| `show_error` | `(const string&: title, const string&: message)` | `void` | Shows an error |
| `ask_yes_no` | `(const string&: title, const string&: message)` | `bool` | Asks a yes or no question |
| `open_file` | `(const string&: title, const string&: start, const std::collections::Vector<FileFilter>&: filters = std::collections::Vector<FileFilter>())`<br>`(const string&: title = "")` | `std::optional::Optional<string>` | Lets the user pick a file, or gives an empty `Optional` if cancelled |
| `open_files` | `(const string&: title, const string&: start, const std::collections::Vector<FileFilter>&: filters = std::collections::Vector<FileFilter>())`<br>`(const string&: title = "")` | `std::collections::Vector<string>` | Lets the user pick several files |
| `save_file` | `(const string&: title, const string&: start, const string&: name, const std::collections::Vector<FileFilter>&: filters = std::collections::Vector<FileFilter>())`<br>`(const string&: title = "")` | `std::optional::Optional<string>` | Lets the user choose where to save, starting with `name` |
| `select_folder` | `(const string&: title, const string&: start)`<br>`(const string&: title = "")` | `std::optional::Optional<string>` | Lets the user pick a folder |

#### `Buttons` (enum)

Which buttons a message box has: `ok`, `ok_cancel`, `yes_no`, `yes_no_cancel` or `retry_cancel` Values: `ok`, `ok_cancel`, `yes_no`, `yes_no_cancel`, `retry_cancel`.

#### `Icon` (enum)

A message box's icon: `info`, `warning`, `error` or `question` Values: `info`, `warning`, `error`, `question`.

#### `Answer` (enum)

The button chosen: `ok`, `cancel`, `yes`, `no` or `retry` Values: `ok`, `cancel`, `yes`, `no`, `retry`.

### `std::windows::dialogs::FileFilter` (struct)

A name and a list of patterns for a file picker, such as `FileFilter("Images", "*.png;*.jpg")`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `name` (field) | | `string` | The name shown |
| `patterns` (field) | | `string` | The patterns, separated by `;` |
| `FileFilter(...)` | `()`<br>`(const string&: n, const string&: p)` | — | An empty filter, or a name and patterns |
