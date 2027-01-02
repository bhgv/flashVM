# cadFace

[English](CAD_CADFACE.md) · [Модуль CAD](CAD_MODULE.ru.md)

Построить плоскую грань с отверстиями.

`cadFace(wire[,hole1,...,hole15])`

Handle плоского замкнутого внешнего контура без самопересечений; до 15 замкнутых копланарных внутренних контуров. Отверстия должны быть целиком внутри внешнего контура, не пересекаться и не касаться друг друга и границы.

## Результат

String: новый непрозрачный handle фигуры текущего открытия.

Загрузить доверенный модуль через [`fvm_native_module_open`](../include/flashvm/native_module.h#L136) и зарегистрировать экспорт через [`fvm_native_module_register`](../include/flashvm/native_module.h#L165). Локальный синхронный callback стека; неверные параметры дают INVALID_ARGUMENT, отказ ядра ERROR, превышение лимита OUT_OF_MEMORY. Общие лимиты и жизненный цикл — в обзоре модуля.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `fvm_native_module_register` | function | [include/flashvm/native_module.h:165](../include/flashvm/native_module.h#L165) |
<!-- source-links:end -->
