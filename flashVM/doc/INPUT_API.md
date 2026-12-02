# Input API (C89)

`flashvm/input.h` defines [`FVM_InputRule`](../include/flashvm/input.h#L37), [`FVM_InputEvent`](../include/flashvm/input.h#L48), [`fvm_input_set_rule`](../include/flashvm/input.h#L61) and [`fvm_input_map`](../include/flashvm/input.h#L65). The host detects touches and swipes, passes gesture type, finger count and direction, and receives a mapped mouse button (left, right, middle, wheel up/down). Mapping is per context. Exact direction wins over wildcard. **There is no touchscreen recognizer or event injection into the Flash display list yet.** See `examples/embedding/input`.


[Keyboard snapshot and Key polling / клавиатурный снимок и опрос Key](KEYBOARD.md) ([RU](KEYBOARD.ru.md)): [`fvm_input_set_keyboard`](../include/flashvm/keyboard.h#L73), [`fvm_input_get_keyboard`](../include/flashvm/keyboard.h#L77), [`fvm_input_reset_keyboard`](../include/flashvm/keyboard.h#L81), [`fvm_standard_keyboard_install`](../include/flashvm/keyboard.h#L127).


[Keyboard listeners / слушатели клавиатуры](KEYBOARD_LISTENERS.md) ([RU](KEYBOARD_LISTENERS.ru.md)): [`fvm_input_add_key_listener`](../include/flashvm/keyboard.h#L88), [`fvm_input_remove_key_listener`](../include/flashvm/keyboard.h#L92), [`fvm_input_dispatch_keyboard`](../include/flashvm/keyboard.h#L108).


[Explicit host keyboard focus / Явный выбор клипа](KEYBOARD_FOCUS.md) ([RU](KEYBOARD_FOCUS.ru.md)): [`fvm_input_set_keyboard_focus`](../include/flashvm/keyboard.h#L97), [`fvm_input_get_keyboard_focus`](../include/flashvm/keyboard.h#L102).

[Selection MovieClip and input TextField focus](SELECTION.md) · [Выбор клипа и поля ввода](SELECTION.ru.md)

Committed UTF-8 enters the focused TextField through [`fvm_input_dispatch_text`](../include/flashvm/input.h#L111).
The host can query focus with [`fvm_input_accepts_text`](../include/flashvm/input.h#L102). [Text input](INPUT_TEXT.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_accepts_text` | function | [include/flashvm/input.h:102](../include/flashvm/input.h#L102) |
| `fvm_input_add_key_listener` | function | [include/flashvm/keyboard.h:88](../include/flashvm/keyboard.h#L88) |
| `fvm_input_dispatch_keyboard` | function | [include/flashvm/keyboard.h:108](../include/flashvm/keyboard.h#L108) |
| `fvm_input_dispatch_text` | function | [include/flashvm/input.h:111](../include/flashvm/input.h#L111) |
| `fvm_input_get_keyboard` | function | [include/flashvm/keyboard.h:77](../include/flashvm/keyboard.h#L77) |
| `fvm_input_get_keyboard_focus` | function | [include/flashvm/keyboard.h:102](../include/flashvm/keyboard.h#L102) |
| `fvm_input_map` | function | [include/flashvm/input.h:65](../include/flashvm/input.h#L65) |
| `fvm_input_remove_key_listener` | function | [include/flashvm/keyboard.h:92](../include/flashvm/keyboard.h#L92) |
| `fvm_input_reset_keyboard` | function | [include/flashvm/keyboard.h:81](../include/flashvm/keyboard.h#L81) |
| `fvm_input_set_keyboard` | function | [include/flashvm/keyboard.h:73](../include/flashvm/keyboard.h#L73) |
| `fvm_input_set_keyboard_focus` | function | [include/flashvm/keyboard.h:97](../include/flashvm/keyboard.h#L97) |
| `fvm_input_set_rule` | function | [include/flashvm/input.h:61](../include/flashvm/input.h#L61) |
| `FVM_InputEvent` | struct | [include/flashvm/input.h:48](../include/flashvm/input.h#L48) |
| `FVM_InputRule` | struct | [include/flashvm/input.h:37](../include/flashvm/input.h#L37) |
| `fvm_standard_keyboard_install` | function | [include/flashvm/keyboard.h:127](../include/flashvm/keyboard.h#L127) |
<!-- source-links:end -->
