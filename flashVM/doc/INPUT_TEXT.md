# Committed text input

[Русский](INPUT_TEXT.ru.md) · [Input API](INPUT_API.md) · [Authored text](SWF_AUTHORED_TEXT.md)

The host sends keys through the keyboard path and carries UTF-8 text through
the text input API. The functions take a live context on its owning VM thread
and are declared in `flashvm/input.h`.

[`fvm_input_accepts_text`](FVM_INPUT_ACCEPTS_TEXT.md) · [`fvm_input_dispatch_text`](FVM_INPUT_DISPATCH_TEXT.md) · [`fvm_input_dispatch_composition`](FVM_INPUT_DISPATCH_COMPOSITION.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_accepts_text` | function | [include/flashvm/input.h:102](../include/flashvm/input.h#L102) |
| `fvm_input_dispatch_composition` | function | [include/flashvm/input.h:128](../include/flashvm/input.h#L128) |
| `fvm_input_dispatch_text` | function | [include/flashvm/input.h:111](../include/flashvm/input.h#L111) |
<!-- source-links:end -->
