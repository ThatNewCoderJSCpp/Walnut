# input

`input` names the keys and mouse buttons, and has the `Modifiers` set for Shift, Control, Alt and the rest. A [`Window`](windows.md) uses these names in its events and in its `key_down`, `mouse_pressed` and other input checks.

```walnut
import module.input
```

Everything is in the namespace `std::input`.

## A first example

```walnut
import module.input
import module.io

using std::input::Key;

function main() -> int {
    std::io::println(std::input::key_name(Key::space), " ", std::input::key_name(Key::f5), " ", std::input::is_arrow(Key::left_arrow));
    std::input::Modifiers: mods = std::input::Modifiers(std::input::modifier::control + std::input::modifier::shift);
    std::io::println(mods, " ", mods.control(), " ", mods.alt());
    return 0;
} end function main
```

This prints `Space F5 1` and `Ctrl+Shift 1 0`.

## Keys

`Key` names a key by where it sits on a US keyboard. A key press has two of them: the **physical** key, which is the key in that spot whatever the layout, and the **logical** key, which is what the layout makes it. On a US keyboard they're the same. On AZERTY, the key to the right of Tab is physically `Key::q` and logically `Key::a`. `KeyKind` says which one you mean: `KeyKind::physical`, `KeyKind::logical` or `KeyKind::either`. A [`Window`](windows.md) has checks for each.



| Group | Names |
|---|---|
| Letters | `a` to `z` |
| Number row | `num0` to `num9` |
| Function keys | `f1` to `f24` |
| Editing | `escape`, `enter`, `tab`, `backspace`, `space`, `insert`, `delete_key`, `home`, `end_key`, `page_up`, `page_down` |
| Arrows | `left_arrow`, `right_arrow`, `up_arrow`, `down_arrow` |
| Punctuation | `minus`, `equals`, `left_bracket`, `right_bracket`, `backslash`, `semicolon`, `quote`, `grave`, `comma`, `period`, `slash`, `non_us_backslash` |
| Locks and system | `caps_lock`, `scroll_lock`, `num_lock`, `print_screen`, `pause`, `menu` |
| Number pad | `numpad0` to `numpad9`, `numpad_divide`, `numpad_multiply`, `numpad_subtract`, `numpad_add`, `numpad_enter`, `numpad_decimal`, `numpad_equals` |
| Modifiers | `left_shift`, `right_shift`, `left_control`, `right_control`, `left_alt`, `right_alt`, `left_meta`, `right_meta` |
| Media and browser | `volume_mute`, `volume_down`, `volume_up`, `media_play_pause`, `media_stop`, `media_next`, `media_previous`, `browser_back`, `browser_forward` |
| Other | `unknown` |

`end`, `delete` and `down` are Walnut keywords, so those keys are `end_key`, `delete_key` and `down_arrow` (and the other arrows match).

| Function | Gives |
|---|---|
| `key_name(key)` | The key's name, such as `"Space"` or `"LeftArrow"` |
| `key_from_name(name)` | The key with that name, ignoring case, or `Key::unknown`. Common other spellings such as `"Esc"` work too |
| `is_letter(key)`, `is_digit(key)`, `is_function_key(key)`, `is_arrow(key)`, `is_modifier(key)` | Which group a key is in. `is_digit` counts the number row and the number pad |
| `key_from_index(n)` | The key with that number, or `Key::unknown` |
| `key_string(key)`, `key_from_string(name)` | The same as `key_name` and `key_from_name` |
| `is_numpad(key)`, `is_punctuation(key)` | More groups |
| `is_layout_dependent(key)` | Whether a layout can move the key: letters, the number row and punctuation |
| `modifier_of(key)` | The `modifier` flag a modifier key sets (`modifier::shift` for both Shift keys), or `modifier::none` |
| `key_kind_name(kind)` | `"Physical"`, `"Logical"` or `"Either"` |

Keys are numbers, so comparing them never compares strings. `key_name` reads Fizmo's key table by index, and `key_from_name` looks the name up in a hashed index.

## Mouse buttons and pointers

`MouseButton` is `no_button`, `left`, `right`, `middle`, `back` or `forward`. `PointerType` is `mouse`, `touch` or `pen`.

## Gamepads

`GamepadButton` names buttons by position, so the same name works for every brand of controller:

- **Face buttons:** `south`, `east`, `west` and `north` (A, B, X and Y on an Xbox pad).
- **Other buttons:** `back`, `guide`, `start`, `left_stick`, `right_stick`, `left_shoulder` and `right_shoulder`.
- **D-pad:** `dpad_up`, `dpad_down`, `dpad_left` and `dpad_right`.
- **Extras:** `misc1`, `paddle1` to `paddle4`, and `touchpad`.

`GamepadAxis` is `left_x`, `left_y`, `right_x`, `right_y`, `left_trigger` or `right_trigger`. A window reads gamepads; see [Gamepads](windows.md#gamepads).

## Modifiers

`Modifiers` is a set of the modifier keys that were held. Its methods are `shift()`, `control()`, `alt()`, `meta()`, `caps_lock()`, `num_lock()`, `alt_gr()`, `none()` and `has(flag)`, and its `bits` field holds the raw flags. The flags are the constants in `std::input::modifier`: `shift`, `control`, `alt`, `meta`, `caps_lock`, `num_lock` and `alt_gr`. Add them together to make a set, as in the example above. `to_string()` gives text such as `"Ctrl+Shift"`, or `"none"`.

## Reference

Every public name in `input`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::input`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `key_name` | `(Key: key)` | `string` | The key's name, such as `"Space"` or `"LeftArrow"` |
| `key_from_index` | `(unsigned long int: index)` | `Key` | The key with that number, or `Key::unknown` |
| `key_from_name` | `(const string&: name)` | `Key` | The key with that name, ignoring case, or `Key::unknown`. Common other spellings such as `"Esc"` work too |
| `is_letter` | `(Key: key)` | `bool` | Whether the key is `a` to `z` |
| `is_digit` | `(Key: key)` | `bool` | Whether the key is on the number row or the number pad |
| `is_function_key` | `(Key: key)` | `bool` | Whether the key is `f1` to `f24` |
| `is_arrow` | `(Key: key)` | `bool` | Whether the key is an arrow key |
| `is_modifier` | `(Key: key)` | `bool` | Whether the key is Shift, Control, Alt or Meta, on either side |
| `key_string` | `(Key: key)` | `string` | The same as `key_name` |
| `key_from_string` | `(const string&: name)` | `Key` | The same as `key_from_name` |
| `key_kind_name` | `(KeyKind: kind)` | `string` | `"Physical"`, `"Logical"` or `"Either"` |
| `is_numpad` | `(Key: key)` | `bool` | Whether the key is on the number pad |
| `is_punctuation` | `(Key: key)` | `bool` | Whether the key is a punctuation key |
| `is_layout_dependent` | `(Key: key)` | `bool` | Whether a keyboard layout can move the key: letters, the number row and punctuation |
| `modifier_of` | `(Key: key)` | `unsigned long int` | The `modifier` flag a modifier key sets (`modifier::shift` for both Shift keys), or `modifier::none` |

#### `Key` (enum)

A key, named by where it sits on a US keyboard. `end`, `delete` and `down` are keywords, so those keys are `end_key`, `delete_key` and `down_arrow` Values: `unknown`, `a`, `b`, `c`, `d`, `e`, `f`, `g`, `h`, `i`, `j`, `k`, `l`, `m`, `n`, `o`, `p`, `q`, `r`, `s`, `t`, `u`, `v`, `w`, `x`, `y`, `z`, `num0`, `num1`, `num2`, `num3`, `num4`, `num5`, `num6`, `num7`, `num8`, `num9`, `f1`, `f2`, `f3`, `f4`, `f5`, `f6`, `f7`, `f8`, `f9`, `f10`, `f11`, `f12`, `f13`, `f14`, `f15`, `f16`, `f17`, `f18`, `f19`, `f20`, `f21`, `f22`, `f23`, `f24`, `escape`, `enter`, `tab`, `backspace`, `space`, `minus`, `equals`, `left_bracket`, `right_bracket`, `backslash`, `semicolon`, `quote`, `grave`, `comma`, `period`, `slash`, `non_us_backslash`, `caps_lock`, `scroll_lock`, `num_lock`, `print_screen`, `pause`, `insert`, `delete_key`, `home`, `end_key`, `page_up`, `page_down`, `left_arrow`, `right_arrow`, `up_arrow`, `down_arrow`, `numpad0`, `numpad1`, `numpad2`, `numpad3`, `numpad4`, `numpad5`, `numpad6`, `numpad7`, `numpad8`, `numpad9`, `numpad_divide`, `numpad_multiply`, `numpad_subtract`, `numpad_add`, `numpad_enter`, `numpad_decimal`, `numpad_equals`, `left_shift`, `right_shift`, `left_control`, `right_control`, `left_alt`, `right_alt`, `left_meta`, `right_meta`, `menu`, `volume_mute`, `volume_down`, `volume_up`, `media_play_pause`, `media_stop`, `media_next`, `media_previous`, `browser_back`, `browser_forward`.

#### `KeyKind` (enum)

Whether a check means the physical key in that spot, the logical key the layout makes it, or either Values: `either`, `logical`, `physical`.

#### `MouseButton` (enum)

A mouse button Values: `no_button`, `left`, `right`, `middle`, `back`, `forward`.

#### `PointerType` (enum)

What a pointer event came from: `mouse`, `touch` or `pen` Values: `mouse`, `touch`, `pen`.

#### `GamepadButton` (enum)

A gamepad button named by position, so the same name works on every brand of controller Values: `south`, `east`, `west`, `north`, `back`, `guide`, `start`, `left_stick`, `right_stick`, `left_shoulder`, `right_shoulder`, `dpad_up`, `dpad_down`, `dpad_left`, `dpad_right`, `misc1`, `paddle1`, `paddle2`, `paddle3`, `paddle4`, `touchpad`.

#### `GamepadAxis` (enum)

A gamepad stick axis or trigger Values: `left_x`, `left_y`, `right_x`, `right_y`, `left_trigger`, `right_trigger`.

### `std::input::modifier`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `none` (constant) | `= 0` | `constexpr unsigned long int` | No modifier |
| `shift` (constant) | `= 1` | `constexpr unsigned long int` | Either Shift key |
| `control` (constant) | `= 2` | `constexpr unsigned long int` | Either Control key |
| `alt` (constant) | `= 4` | `constexpr unsigned long int` | Either Alt key |
| `meta` (constant) | `= 8` | `constexpr unsigned long int` | Either Meta key (Windows or Command) |
| `caps_lock` (constant) | `= 16` | `constexpr unsigned long int` | Caps Lock is on |
| `num_lock` (constant) | `= 32` | `constexpr unsigned long int` | Num Lock is on |
| `alt_gr` (constant) | `= 64` | `constexpr unsigned long int` | AltGr, the right Alt on many layouts |

### `std::input::Modifiers` (struct)

The set of modifier keys that were held.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `bits` (field) | | `unsigned long int` | The raw flags, added together from `std::input::modifier` |
| `Modifiers(...)` | `()`<br>`(unsigned long int: raw)` | — | No modifiers, or the given flags |
| `shift` | `()` | `bool` | Whether Shift was held |
| `control` | `()` | `bool` | Whether Control was held |
| `alt` | `()` | `bool` | Whether Alt was held |
| `meta` | `()` | `bool` | Whether Meta was held |
| `caps_lock` | `()` | `bool` | Whether Caps Lock was on |
| `num_lock` | `()` | `bool` | Whether Num Lock was on |
| `alt_gr` | `()` | `bool` | Whether AltGr was held |
| `has` | `(unsigned long int: flag)` | `bool` | Whether a flag from `std::input::modifier` is in the set |
| `none` | `()` | `bool` | True when no modifier was held |
| `to_string` | `()` | `string` | Text such as `"Ctrl+Shift"`, or `"none"` |
