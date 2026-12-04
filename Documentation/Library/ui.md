# ui

`ui` builds windowed user interfaces from widgets: labels, buttons, checkboxes, toggles, sliders, progress bars, dropdowns, text and number fields, radio buttons, color pickers, tabs and scroll areas, laid out in stacks and panels. It handles the mouse, keyboard, focus, tooltips and text entry, and draws with a dark or light theme. It's Fizmo's `fizmo::ui`.

```walnut
import module.ui
```

Everything is in the namespace `std::ui`. It uses a [`Window`](windows.md) and a [`Renderer`](graphics.md).

## A first example

```walnut
import module.ui
import module.colors
import module.io

using std::ui::Ui;
using std::ui::Panel;
using std::ui::Label;
using std::ui::Button;
using std::ui::Slider;
using std::ui::TextField;

function main() -> int {
    std::windows::Window: win = std::windows::Window::open("Settings", 400, 260);
    std::graphics::Renderer: r = std::graphics::Renderer::make(win);
    Ui: ui = Ui::make(win);
    Panel: panel = Panel::make();
    Label: title = Label::make("Settings");
    title.set_bold();
    TextField: name = TextField::make("", "Your name");
    Slider: volume = Slider::make(0.5, 0.0, 1.0);
    Button: save = Button::make("Save");
    panel.add(title);
    panel.add(name);
    panel.add(volume);
    panel.add(save);
    ui.add(panel);
    long int: frames = 0;
    while (win.poll() && frames < 3) {
        if (save.clicked()) then {
            std::io::println("saved ", name.text_value(), " at volume ", volume.value());
        }
        if (frames == 1) then {
            name.set_text("Ada");
            save.click();
        }
        ui.update(0.016);
        r.begin_frame();
        r.clear(std::colors::predefined::black);
        ui.draw(r);
        r.present();
        frames = frames + 1;
    }
    return 0;
} end function main
```

This prints `saved Ada at volume 0.5`. `save.click()` stands in for the user clicking the button; in a real program the clicks come from the mouse and keyboard.

## Running a Ui

| Written | Does |
|---|---|
| `Ui::make(window)` | Makes a Ui that listens to the window's mouse and keyboard |
| `add(widget)`, `remove(widget)`, `root()` | Widgets go into the root, a vertical `Stack` filling the window |
| `update(dt)` | Advances animations, tooltips and key repeat; call it once per frame |
| `draw(renderer)` | Lays the widgets out to the window's size and draws them, between `begin_frame()` and `present()` |
| `set_dark()`, `set_light()`, `set_accent(color)`, `set_font(name)`, `set_font_size(px)`, `set_scale(scale)` | The look |
| `wants_mouse()`, `wants_keyboard()` | Whether the Ui is using the mouse or keyboard, so a game behind it can ignore them |
| `alert(title, message)`, `modal_open()` | A message shown over everything, with an OK button |
| `clear_focus()` | Takes the keyboard focus away from any widget |

## Widgets

Each widget is made with a static `make` function (`Button::make("OK")`), changed with its methods, and then added to a container or the Ui. Copies of a widget variable refer to the same widget.

Widgets don't take callbacks. Instead, each one remembers what happened, and the program asks once per frame: `button.clicked()` is `true` once for each click, and `changed()` is `true` once after the value changes. This fits the usual `while (win.poll())` loop.

| Widget | Made with | Main methods |
|---|---|---|
| `Label` | `Label::make(text)` | `set_text`, `text_value`, `set_color`, `set_font_size`, `set_bold`, `set_muted`, `set_align` |
| `Button` | `Button::make(text)` | `clicked()`, `click()`, `set_text`, `text_value`, `set_style(ButtonStyle::normal / primary / danger / flat)` |
| `Checkbox`, `Toggle` | `make(text, on = false)` | `checked()`, `set_checked`, `changed()`, `set_text` |
| `Slider` | `make()`, `make(value, min, max)`, `make(value, min, max, step)` | `value()`, `set_value`, `set_range`, `set_step`, `set_show_value(on, decimals)`, `changed()`, `released()`, `dragging()` |
| `ProgressBar` | `ProgressBar::make(value)` | `set_value` (0.0 to 1.0), `value()`, `set_indeterminate`, `set_show_text`, `set_text`, `set_color` |
| `Spinner` | `Spinner::make(size)` | A busy indicator; `set_color` |
| `Dropdown` | `Dropdown::make(items)` | `selected()`, `selected_text()`, `set_selected`, `add_item`, `set_items`, `item_count()`, `set_placeholder`, `set_searchable`, `changed()` |
| `TextField` | `make(text = "")`, `make(text, placeholder)` | `text_value()`, `set_text`, `changed()`, `submitted()` (Enter), `set_password`, `set_read_only`, `set_max_length`, `set_allowed_chars`, `select_all` |
| `IntField` | `make(value)`, `make(value, min, max, step = 1)` | `value()`, `set_value`, `set_range`, `set_spin_buttons`, `changed()`, `submitted()` |
| `FloatField` | `make(value)`, `make(value, min, max, step)` | The same with floats, plus `set_step` and `set_decimals`. Both number fields also accept typed expressions such as `2*3+1` |
| `ColorPicker` | `ColorPicker::make(color, alpha = true)` | `color()`, `set_color`, `set_alpha_enabled`, `changed()` |
| `RadioGroup` | `RadioGroup::make()` | `option(text, value)` makes a `RadioButton` to add to a container; `selected()` gives the chosen value, and `set_selected` and `changed()` work as usual |
| `Separator` | `Separator::make(vertical = false)` | A thin line |
| `Spacer` | `Spacer::make(flex = 1.0)` | Empty space that takes up the room left over |

Every widget also has `set_size`, `set_width`, `set_height`, `set_min_size`, `set_max_size`, `set_flex` (how much spare room it takes), `set_visible`, `set_enabled`, `set_tooltip`, `set_id`, `hovered()`, `focused()`, `focus()`, and `x()`, `y()`, `width()` and `height()` from the last layout.

## Containers

| Container | Made with | Does |
|---|---|---|
| `Stack` | `Stack::vertical(spacing = 6.0)`, `Stack::horizontal(spacing = 6.0)` | Lays its children out in a column or a row |
| `Panel` | `Panel::make(horizontal = false)` | A stack with a background, border and padding |
| `ScrollView` | `ScrollView::make()` | Scrolls one child set with `set_content(widget)`; `scroll_to`, `scroll_x()`, `scroll_y()`, `set_scroll_directions(horizontal, vertical)` |
| `TabView` | `TabView::make()` | `add_tab(title, widget)`, `selected()`, `set_selected`, `tab_count()`, `changed()` |

Stacks and panels have `add(widget)`, `remove(widget)`, `child_count()`, `set_spacing`, `set_padding`, `set_background(color)`, `set_border(color)`, `set_radius`, and `set_main_align` and `set_cross_align` with an `Align`: `start`, `center`, `finish` or `stretch`. (`end` is a Walnut keyword, so the last one is `finish`.) A widget can be in one container at a time; adding it somewhere else moves it.

## Errors

`Ui::make`, `add` and `remove` throw a `std::errors::ui_error` when they can't do what was asked. Its `what()` (or its `message` field) says why.

## Reference

Every public name in `ui`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::ui_error` (class)

Thrown for a widget that doesn't exist any more or a value out of range.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `ui_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::ui`

#### `Align` (enum)

Where children sit: `start`, `center`, `finish` or `stretch` Values: `start`, `center`, `finish`, `stretch`.

#### `ButtonStyle` (enum)

`normal`, `primary`, `danger` or `flat` Values: `normal`, `primary`, `danger`, `flat`.

### `std::ui::Widget` (class)

Any widget, as containers hold them.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Widget(...)` | `()` | — | No widget |
| `valid` | `()` | `bool` | Whether it refers to a widget |
| `widget` | `()` | `Widget` | Itself |

### `std::ui::Label` (class)

A line of text.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Label(...)` | `()` | — | An empty label |
| `make` (static) | `(const string&: t = "")` | `Label` | A label with that text |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_text` | `(const string&: t)` | `void` | Changes the text |
| `text_value` | `()` | `string` | The text |
| `set_font_size` | `(float: px)` | `void` | The text size |
| `set_bold` | `(bool: on = true)` | `void` | Makes it bold |
| `set_muted` | `(bool: on = true)` | `void` | Draws it in the theme's quieter color |
| `set_color` | `(const Color&: c)` | `void` | The text color |
| `set_align` | `(Align: a)` | `void` | How the text sits in its box |

### `std::ui::Button` (class)

A push button.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Button(...)` | `()` | — | An empty button |
| `make` (static) | `(const string&: t = "")` | `Button` | A button with that text |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_text` | `(const string&: t)` | `void` | Changes the text |
| `text_value` | `()` | `string` | The text |
| `click` | `()` | `void` | Acts as if it were clicked |
| `set_style` | `(ButtonStyle: s)` | `void` | `normal`, `primary`, `danger` or `flat` |
| `clicked` | `()` | `bool` | `true` once for each click since the last call |

### `std::ui::Checkbox` (class)

A box that's ticked or not.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Checkbox(...)` | `()` | — | An unticked checkbox |
| `make` (static) | `(const string&: t = "", bool: on = false)` | `Checkbox` | A checkbox with text, ticked or not |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_text` | `(const string&: t)` | `void` | Changes the text |
| `text_value` | `()` | `string` | The text |
| `checked` | `()` | `bool` | Whether it's ticked |
| `set_checked` | `(bool: on)` | `void` | Ticks or unticks it |
| `changed` | `()` | `bool` | `true` once after it changes |

### `std::ui::Toggle` (class)

An on/off switch.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Toggle(...)` | `()` | — | A switch that's off |
| `make` (static) | `(const string&: t = "", bool: on = false)` | `Toggle` | A switch with text, on or off |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_text` | `(const string&: t)` | `void` | Changes the text |
| `text_value` | `()` | `string` | The text |
| `checked` | `()` | `bool` | Whether it's on |
| `set_checked` | `(bool: on)` | `void` | Turns it on or off |
| `changed` | `()` | `bool` | `true` once after it changes |

### `std::ui::Slider` (class)

Picks a number by dragging.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Slider(...)` | `()` | — | A slider from 0 to 1 |
| `make` (static) | `()`<br>`(float: value, float: min_value, float: max_value)`<br>`(float: value, float: min_value, float: max_value, float: step)` | `Slider` | A slider with a value, range and step |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `value` | `()` | `float` | The value |
| `set_value` | `(float: v)` | `void` | Sets the value |
| `set_range` | `(float: min_value, float: max_value)` | `void` | The smallest and largest values |
| `set_step` | `(float: step)` | `void` | The step it snaps to |
| `set_show_value` | `(bool: on, unsigned long int: decimals = 2)` | `void` | Shows the value beside it, with that many decimals |
| `dragging` | `()` | `bool` | Whether it's being dragged |
| `changed` | `()` | `bool` | `true` once after the value changes |
| `released` | `()` | `bool` | `true` once when the drag ends |

### `std::ui::ProgressBar` (class)

Shows how far something has got.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `ProgressBar(...)` | `()` | — | An empty bar |
| `make` (static) | `(float: value = 0.0)` | `ProgressBar` | A bar at `value`, 0 to 1 |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `value` | `()` | `float` | How full it is |
| `set_value` | `(float: v)` | `void` | Sets how full it is, 0 to 1 |
| `set_indeterminate` | `(bool: on = true)` | `void` | Shows movement without a value, for unknown lengths |
| `set_show_text` | `(bool: on)` | `void` | Shows the percentage or text |
| `set_text` | `(const string&: t)` | `void` | Text to show instead of the percentage |
| `set_color` | `(const Color&: c)` | `void` | The bar's color |

### `std::ui::Spinner` (class)

A busy indicator.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Spinner(...)` | `()` | — | A spinner |
| `make` (static) | `(float: size = 20.0)` | `Spinner` | A spinner of that size |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_color` | `(const Color&: c)` | `void` | Its color |

### `std::ui::Dropdown` (class)

Picks one item from a list.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Dropdown(...)` | `()` | — | An empty dropdown |
| `make` (static) | `(const std::collections::Vector<string>&: items = std::collections::Vector<string>())` | `Dropdown` | A dropdown of these items |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `add_item` | `(const string&: item)` | `void` | Adds an item |
| `set_items` | `(const std::collections::Vector<string>&: items)` | `void` | Replaces the items |
| `item_count` | `()` | `unsigned long int` | How many items |
| `selected` | `()` | `unsigned long int` | The chosen item's index |
| `selected_text` | `()` | `string` | The chosen item's text |
| `set_selected` | `(unsigned long int: index)` | `void` | Chooses an item |
| `set_placeholder` | `(const string&: t)` | `void` | Text shown when nothing is chosen |
| `set_searchable` | `(bool: on)` | `void` | Lets the user type to filter the items |
| `changed` | `()` | `bool` | `true` once after the choice changes |

### `std::ui::TextField` (class)

A one-line text box.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TextField(...)` | `()` | — | An empty text box |
| `make` (static) | `(const string&: t = "")`<br>`(const string&: t, const string&: placeholder)` | `TextField` | A text box with text and an optional placeholder |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_text` | `(const string&: t)` | `void` | Changes the text |
| `text_value` | `()` | `string` | The text |
| `set_placeholder` | `(const string&: t)` | `void` | Text shown when it's empty |
| `set_max_length` | `(unsigned long int: length)` | `void` | The most characters |
| `set_password` | `(bool: on)` | `void` | Hides the characters |
| `set_read_only` | `(bool: on)` | `void` | Stops typing |
| `set_allowed_chars` | `(const string&: chars)` | `void` | Only accepts characters from a `CharSet` |
| `select_all` | `()` | `void` | Selects all the text |
| `changed` | `()` | `bool` | `true` once after the text changes |
| `submitted` | `()` | `bool` | `true` once after Enter |

### `std::ui::IntField` (class)

A whole-number box with optional spin buttons.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `IntField(...)` | `()` | — | A field at 0 |
| `make` (static) | `(long int: value = 0)`<br>`(long int: value, long int: min_value, long int: max_value, long int: step = 1)` | `IntField` | A field with a value, and optionally a range and step |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_spin_buttons` | `(bool: on)` | `void` | Shows or hides the up and down buttons |
| `value` | `()` | `long int` | The value |
| `set_value` | `(long int: v)` | `void` | Sets the value |
| `set_range` | `(long int: min_value, long int: max_value)` | `void` | The smallest and largest values |
| `changed` | `()` | `bool` | `true` once after the value changes |
| `submitted` | `()` | `bool` | `true` once after Enter |

### `std::ui::FloatField` (class)

A number box that also accepts typed expressions such as `2*3+1`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `FloatField(...)` | `()` | — | A field at 0 |
| `make` (static) | `(float: value = 0.0)`<br>`(float: value, float: min_value, float: max_value, float: step)` | `FloatField` | A field with a value, and optionally a range and step |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `value` | `()` | `float` | The value |
| `set_value` | `(float: v)` | `void` | Sets the value |
| `set_range` | `(float: min_value, float: max_value)` | `void` | The smallest and largest values |
| `set_step` | `(float: step)` | `void` | How much the spin buttons step |
| `set_decimals` | `(unsigned long int: decimals)` | `void` | How many decimals are shown |
| `set_spin_buttons` | `(bool: on)` | `void` | Shows or hides the up and down buttons |
| `changed` | `()` | `bool` | `true` once after the value changes |
| `submitted` | `()` | `bool` | `true` once after Enter |

### `std::ui::ColorPicker` (class)

Picks a color.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `ColorPicker(...)` | `()` | — | A picker at black |
| `make` (static) | `(const Color&: c = Color(255, 255, 255), bool: alpha = true)` | `ColorPicker` | A picker at a color, with or without alpha |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_alpha_enabled` | `(bool: on)` | `void` | Sets whether alpha can be picked |
| `color` | `()` | `Color` | The color |
| `set_color` | `(const Color&: c)` | `void` | Sets the color |
| `changed` | `()` | `bool` | `true` once after the color changes |

### `std::ui::Separator` (class)

A thin line between widgets.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Separator(...)` | `()` | — | A horizontal line |
| `make` (static) | `(bool: vertical = false)` | `Separator` | A line, vertical if asked |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |

### `std::ui::Spacer` (class)

Empty space that takes up the room left over.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Spacer(...)` | `()` | — | A spacer |
| `make` (static) | `(float: flex = 1.0)` | `Spacer` | A spacer with a flex |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |

### `std::ui::Stack` (class)

Lays its children out in a column or a row.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Stack(...)` | `()` | — | A vertical stack |
| `vertical` (static) | `(float: spacing = 6.0)` | `Stack` | A column with that spacing |
| `horizontal` (static) | `(float: spacing = 6.0)` | `Stack` | A row with that spacing |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `add<W>` | `(const W&: child)` | `void` | Adds a child at the end |
| `remove<W>` | `(const W&: child)` | `bool` | Removes a child |
| `child_count` | `()` | `unsigned long int` | How many children |
| `set_spacing` | `(float: spacing)` | `void` | The space between children |
| `set_padding` | `(float: padding)` | `void` | The space inside its edges |
| `set_radius` | `(float: radius)` | `void` | How round its corners are |
| `set_background` | `(const Color&: c)` | `void` | Its background color |
| `set_border` | `(const Color&: c)` | `void` | Its border color |
| `set_cross_align` | `(Align: a)` | `void` | How children sit across the layout direction |
| `set_main_align` | `(Align: a)` | `void` | How children sit along the layout direction |

### `std::ui::Panel` (class)

A stack with a background, border and padding.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Panel(...)` | `()` | — | A vertical panel |
| `make` (static) | `(bool: horizontal = false)` | `Panel` | A panel, horizontal if asked |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `add<W>` | `(const W&: child)` | `void` | Adds a child at the end |
| `remove<W>` | `(const W&: child)` | `bool` | Removes a child |
| `child_count` | `()` | `unsigned long int` | How many children |
| `set_spacing` | `(float: spacing)` | `void` | The space between children |
| `set_padding` | `(float: padding)` | `void` | The space inside its edges |
| `set_radius` | `(float: radius)` | `void` | How round its corners are |
| `set_background` | `(const Color&: c)` | `void` | Its background color |
| `set_border` | `(const Color&: c)` | `void` | Its border color |
| `set_cross_align` | `(Align: a)` | `void` | How children sit across the layout direction |
| `set_main_align` | `(Align: a)` | `void` | How children sit along the layout direction |

### `std::ui::ScrollView` (class)

Scrolls one child.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `ScrollView(...)` | `()` | — | An empty scroll view |
| `make` (static) | `()` | `ScrollView` | An empty scroll view |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `set_scroll_directions` | `(bool: horizontal, bool: vertical)` | `void` | Which ways it scrolls |
| `scroll_to` | `(float: x, float: y)` | `void` | Scrolls to a position |
| `scroll_x` | `()` | `float` | How far it has scrolled sideways |
| `scroll_y` | `()` | `float` | How far it has scrolled down |
| `set_content<W>` | `(const W&: child)` | `void` | The child to scroll |

### `std::ui::TabView` (class)

Pages with a tab for each.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TabView(...)` | `()` | — | No tabs |
| `make` (static) | `()` | `TabView` | No tabs |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `tab_count` | `()` | `unsigned long int` | How many tabs |
| `selected` | `()` | `unsigned long int` | The open tab's index |
| `set_selected` | `(unsigned long int: index)` | `void` | Opens a tab |
| `add_tab<W>` | `(const string&: title, const W&: page)` | `void` | Adds a page with a title |
| `changed` | `()` | `bool` | `true` once after the tab changes |

### `std::ui::RadioButton` (class)

One choice of a `RadioGroup`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `RadioButton(...)` | `()` | — | An empty button; `RadioGroup::option` makes real ones |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `checked` | `()` | `bool` | Whether it's the chosen one |
| `set_checked` | `(bool: on)` | `void` | Chooses it |

### `std::ui::RadioGroup` (class)

A set of choices where only one can be picked.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `RadioGroup(...)` | `()` | — | An empty group |
| `make` (static) | `()` | `RadioGroup` | An empty group |
| `set_size` | `(float: width, float: height)` | `void` | Sets the width and height |
| `set_width` | `(float: width)` | `void` | Sets the width |
| `set_height` | `(float: height)` | `void` | Sets the height |
| `set_min_size` | `(float: width, float: height)` | `void` | The smallest it may be laid out |
| `set_max_size` | `(float: width, float: height)` | `void` | The largest it may be laid out |
| `set_flex` | `(float: flex)` | `void` | How much spare room it takes, compared with its siblings |
| `set_visible` | `(bool: visible)` | `void` | Shows or hides it |
| `visible` | `()` | `bool` | Whether it's shown |
| `set_enabled` | `(bool: enabled)` | `void` | Enables or greys it out |
| `enabled` | `()` | `bool` | Whether it's enabled |
| `set_tooltip` | `(const string&: tip)` | `void` | Text shown when the mouse rests on it |
| `set_id` | `(const string&: id_value)` | `void` | A name for finding it |
| `id` | `()` | `string` | Its name |
| `hovered` | `()` | `bool` | Whether the mouse is over it |
| `focused` | `()` | `bool` | Whether it has the keyboard focus |
| `focus` | `()` | `void` | Gives it the keyboard focus |
| `widget` | `()` | `Widget` | The underlying `Widget`, for adding to containers |
| `x` | `()` | `float` | Its left edge from the last layout |
| `y` | `()` | `float` | Its top edge from the last layout |
| `width` | `()` | `float` | Its width from the last layout |
| `height` | `()` | `float` | Its height from the last layout |
| `selected` | `()` | `long int` | The chosen value |
| `set_selected` | `(long int: value)` | `void` | Chooses by value |
| `option` | `(const string&: label, long int: value)` | `RadioButton` | Makes a `RadioButton` for a value, to add to a container |
| `changed` | `()` | `bool` | `true` once after the choice changes |

### `std::ui::Ui` (class)

Widgets drawn over a window: it lays them out, handles their input and draws them with a renderer.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Ui(...)` | `()`<br>`(const Window&: window)` | — | No Ui |
| `make` (static) | `(const Window&: window)` | `Ui` | A Ui that listens to a window's mouse and keyboard |
| `add<W>` | `(const W&: child)` | `void` | Adds a widget to the root |
| `remove<W>` | `(const W&: child)` | `bool` | Removes a widget |
| `root` | `()` | `Stack` | The root, a vertical `Stack` filling the window |
| `update` | `(float: dt)` | `void` | Advances animations, tooltips and key repeat; call once a frame |
| `draw` | `(Renderer&: renderer)` | `void` | Lays the widgets out to the window's size and draws them |
| `set_dark` | `()` | `void` | The dark theme |
| `set_light` | `()` | `void` | The light theme |
| `set_font_size` | `(float: px)` | `void` | The text size |
| `set_font` | `(const string&: name)` | `void` | The font |
| `set_scale` | `(float: scale)` | `void` | Scales everything |
| `scale` | `()` | `float` | The scale |
| `wants_mouse` | `()` | `bool` | Whether the Ui is using the mouse, so a game behind it can ignore it |
| `wants_keyboard` | `()` | `bool` | Whether the Ui is using the keyboard |
| `alert` | `(const string&: title, const string&: message)` | `void` | Shows a message over everything with an OK button |
| `modal_open` | `()` | `bool` | Whether such a message is showing |
| `clear_focus` | `()` | `void` | Takes the keyboard focus from every widget |
| `set_accent` | `(const Color&: c)` | `void` | The accent color |
