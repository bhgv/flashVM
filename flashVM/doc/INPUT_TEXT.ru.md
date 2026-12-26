# Подтверждённый текстовый ввод

[English](INPUT_TEXT.md) · [Интерфейс ввода](INPUT_API.ru.md) · [Текст из SWF](SWF_AUTHORED_TEXT.ru.md)

Хост передаёт нажатия клавиатурным путём, а текст в UTF-8 через функции
`flashvm/input.h`. Их вызывают с действующим контекстом VM в потоке владельца.

[`fvm_input_accepts_text`](FVM_INPUT_ACCEPTS_TEXT.ru.md) · [`fvm_input_dispatch_text`](FVM_INPUT_DISPATCH_TEXT.ru.md) · [`fvm_input_dispatch_composition`](FVM_INPUT_DISPATCH_COMPOSITION.ru.md)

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
