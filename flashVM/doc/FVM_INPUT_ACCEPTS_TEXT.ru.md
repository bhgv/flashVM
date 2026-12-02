# fvm_input_accepts_text

[English](FVM_INPUT_ACCEPTS_TEXT.md) · [Ввод текста](INPUT_TEXT.ru.md)

Обе функции объявлены в `flashvm/input.h` и входят в библиотеку FlashVM с интерфейсом C89.

`fvm_input_accepts_text(context, enabled)` записывает 1 по обязательному
указателю `int *enabled`, когда в фокусе находится размещённый редактируемый
TextField, иначе 0. SDL-хост использует ответ для включения и отключения
текстового ввода. Ссылка на отсоединённое поле снимается с корня фокуса.
Вызывающий получает только признак. Успех возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44), при ошибке
выходной параметр сохраняется. Нулевой аргумент, недоступный контекст или
некорректный граф фокуса приводят к ошибке проверки. Ошибки поиска передаются
вызывающему.
При нехватке памяти поиск возвращает [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46).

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
