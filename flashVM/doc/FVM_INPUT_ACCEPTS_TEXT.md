# fvm_input_accepts_text

[Русский](FVM_INPUT_ACCEPTS_TEXT.ru.md) · [Text input](INPUT_TEXT.md)

Both functions are declared in `flashvm/input.h` and provided by the FlashVM C89 library.

`fvm_input_accepts_text(context, enabled)` writes 1 to the required `int *enabled`
when an attached input TextField holds keyboard focus, otherwise 0. An SDL
host uses the result to start or stop platform text input. A detached target
is released from the context focus root. No object is returned to the caller.
The function returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on success and preserves the output on error.
A null argument, an unavailable context or an invalid focus graph returns a
validation error. Focus lookup failures propagate.
A lookup can also return [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_accepts_text` | function | [include/flashvm/input.h:102](../include/flashvm/input.h#L102) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
