# Committed text input

[Русский](INPUT_TEXT.ru.md) · [Input API](INPUT_API.md) · [Authored text](SWF_AUTHORED_TEXT.md)

Both functions take a live [`FVM_Context`](../src/core/runtime.hpp#L246) on its owning VM thread and are
declared in `flashvm/input.h`. The host sends platform key events through its
keyboard path and commits composed text as UTF-8 separately.

[`fvm_input_accepts_text`](FVM_INPUT_ACCEPTS_TEXT.md) · [`fvm_input_dispatch_text`](FVM_INPUT_DISPATCH_TEXT.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:246](../src/core/runtime.hpp#L246) |
| `fvm_input_accepts_text` | function | [include/flashvm/input.h:102](../include/flashvm/input.h#L102) |
| `fvm_input_dispatch_text` | function | [include/flashvm/input.h:111](../include/flashvm/input.h#L111) |
<!-- source-links:end -->
