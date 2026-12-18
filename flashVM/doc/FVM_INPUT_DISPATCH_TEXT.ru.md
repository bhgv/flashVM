# fvm_input_dispatch_text

[English](FVM_INPUT_DISPATCH_TEXT.md) · [Ввод текста](INPUT_TEXT.ru.md)

Обе функции объявлены в `flashvm/input.h` и входят в библиотеку FlashVM с интерфейсом C89.

`fvm_input_dispatch_text(context, bytes, size)` заимствует ровно `size` байт
на время синхронного вызова. Нулевой терминатор в размер не входит.
Нулевой указатель допустим при нулевом размере. За один вызов принимается
до 16 384 байт. Поле заменяет выделенный диапазон и перемещает каретку по
границам символов Unicode с учётом `maxChars`. Переносы принимаются в
многострочном режиме. Позиции выделения выражены в единицах UTF-16.
После правки `onChanged` получают поле и слушатели из снимка списка.
В поле AS3 событие `textInput` позволяет отменить вставку, а после записи
правки поле отправляет `change`.

Без поля в фокусе, при пустом вводе или если поле не приняло ни одного
символа функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44). Некорректный UTF-8, повторный вход
из доставки события сцены, вызов при сборке мусора или уничтожении контекста
дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Ошибки раскладки, выделения памяти и
обработчиков передаются вызывающему. Если обработчик завершился ошибкой
после публикации правки, новый текст сохраняется. Строку чтения и выбранный
результат метода ввода передают через [API композиции](FVM_INPUT_DISPATCH_COMPOSITION.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_dispatch_text` | function | [include/flashvm/input.h:111](../include/flashvm/input.h#L111) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
<!-- source-links:end -->
