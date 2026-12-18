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
| `phase` | `FVM_TEXT_COMPOSITION_UPDATE` stores the latest reading. `FVM_TEXT_COMPOSITION_COMMIT` consumes the reading and applies a candidate. `FVM_TEXT_COMPOSITION_CANCEL` discards it. |
| `bytes`, `size` | Borrowed UTF-8 and its byte count, excluding any terminator. The limit is 16,384 bytes. Update requires at least one byte. Cancel takes a null pointer and a zero size. |

The context records the current keyboard focus revision with the reading.
Commit consumes that reading once. If focus has changed or the field has
detached, commit discards the reading and returns `FVM_OK`. An empty candidate
finishes without an edit. For AS3, a completed composition delivers
`IMEEvent.IME_COMPOSITION` to `System.ime` with the reading string. The focused
field receives the candidate through cancelable `TextEvent.TEXT_INPUT`.
The default editor applies its selection, `restrict` and `maxChars` rules.
The field then dispatches `Event.CHANGE` after a published edit.

The return value is `FVM_OK` on success or a discarded commit.
`FVM_INVALID_ARGUMENT` indicates an unsupported phase, invalid text, recursive
input delivery, collection or teardown. Allocation, event and layout errors
propagate. A committed edit survives an error in its change listener.

In the SDL2 desktop player, `SDL_TEXTEDITING` supplies the reading.
SDL2 2.0.22 and later also supply extended editing packets. `SDL_TEXTINPUT`
supplies the chosen text, and native window focus loss cancels the reading.
The host forwards ordinary UTF-8 input separately. [SDL adapter](../frontend/common/sdl_text_composition.inc) · [Runtime implementation](../src/standard/text_input_dispatch.inc) · [Playback tests](../tests/reference/avm2_text_composition.cpp)
