# fvm_input_dispatch_composition

[Русский](FVM_INPUT_DISPATCH_COMPOSITION.ru.md) · [Text input](INPUT_TEXT.md)

Use the C89 entry point in `flashvm/input.h` to deliver an input method's reading
and candidate together with their focus lifetime.

```c
FVM_Result fvm_input_dispatch_composition(FVM_Context *context, unsigned int phase,
                                         const char *bytes, size_t size);
```

| Parameter | Meaning |
| --- | --- |
| `context` | Live VM context, used on its owner thread. |
| `phase` | [`FVM_TEXT_COMPOSITION_UPDATE`](../include/flashvm/input.h#L118) stores the latest reading. [`FVM_TEXT_COMPOSITION_COMMIT`](../include/flashvm/input.h#L119) consumes the reading and applies a candidate. [`FVM_TEXT_COMPOSITION_CANCEL`](../include/flashvm/input.h#L120) discards it. |
| `bytes`, `size` | Borrowed UTF-8 and its byte count, excluding any terminator. The limit is 16,384 bytes. Update requires at least one byte. Cancel takes a null pointer and a zero size. |

The context records the current keyboard focus revision with the reading.
Commit consumes that reading once. If focus has changed or the field has
detached, commit discards the reading and returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). An empty candidate
finishes without an edit. For AS3, a completed composition delivers
`IMEEvent.IME_COMPOSITION` to `System.ime` with the reading string. The focused
field receives the candidate through cancelable `TextEvent.TEXT_INPUT`.
The default editor applies its selection, `restrict` and `maxChars` rules.
The field then dispatches `Event.CHANGE` after a published edit.

The return value is [`FVM_OK`](../include/flashvm/flashvm.h#L44) on success or a discarded commit.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) indicates an unsupported phase, invalid text, recursive
input delivery, collection or teardown. Allocation, event and layout errors
propagate. A committed edit survives an error in its change listener.

In the SDL2 desktop player, `SDL_TEXTEDITING` supplies the reading.
SDL2 2.0.22 and later also supply extended editing packets. `SDL_TEXTINPUT`
supplies the chosen text, and native window focus loss cancels the reading.
The host forwards ordinary UTF-8 input separately. [SDL adapter](../frontend/common/sdl_text_composition.inc) · [Runtime implementation](../src/standard/text_input_dispatch.inc) · [Playback tests](../tests/reference/avm2_text_composition.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
| `fvm_input_dispatch_composition` | function | [include/flashvm/input.h:128](../include/flashvm/input.h#L128) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_COMPOSITION_CANCEL` | enum constant | [include/flashvm/input.h:120](../include/flashvm/input.h#L120) |
| `FVM_TEXT_COMPOSITION_COMMIT` | enum constant | [include/flashvm/input.h:119](../include/flashvm/input.h#L119) |
| `FVM_TEXT_COMPOSITION_UPDATE` | enum constant | [include/flashvm/input.h:118](../include/flashvm/input.h#L118) |
<!-- source-links:end -->
