# Подтверждённый текстовый ввод

[English](INPUT_TEXT.md) · [Интерфейс ввода](INPUT_API.ru.md) · [Текст из SWF](SWF_AUTHORED_TEXT.ru.md)

Обе функции из `flashvm/input.h` принимают живой [`FVM_Context`](../src/core/runtime.hpp#L352) и вызываются
в его потоке-владельце. Хост передаёт нажатия своим клавиатурным путём.
Подтверждённый платформой текст передаётся отдельно в UTF-8.

[`fvm_input_accepts_text`](FVM_INPUT_ACCEPTS_TEXT.ru.md) · [`fvm_input_dispatch_text`](FVM_INPUT_DISPATCH_TEXT.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `fvm_input_accepts_text` | function | [include/flashvm/input.h:102](../include/flashvm/input.h#L102) |
| `fvm_input_dispatch_text` | function | [include/flashvm/input.h:111](../include/flashvm/input.h#L111) |
<!-- source-links:end -->
