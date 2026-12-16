# fvm_debug_set_abc_source_condition

[English](FVM_DEBUG_SET_ABC_SOURCE_CONDITION.md) · [Отладчик ABC](AVM2_SOURCE_DEBUG.ru.md)

Устанавливает условную точку ABC по точному пути исходника и строке.
Подключите `flashvm/source_debug.h` и библиотеку FlashVM.

```c
FVM_Result fvm_debug_set_abc_source_condition(
    FVM_Context *context, const char *path, unsigned long line,
    const char *expression, size_t size);
```

- `context` задаёт VM. Вызывайте функцию в потоке владельца между
  запусками VM или на подтверждённой остановке отладчика.
- `path` содержит точное имя из `debugfile` ABC с завершающим нулём.
  `line` задаёт номер строки от единицы.
- `expression` содержит условие до 256 байт. `size` задаёт его длину
  без завершающего нуля. Нулевой размер устанавливает обычную точку.

VM копирует путь и разобранное условие. Точку можно установить до загрузки
фильма. Для удаления вызовите [`fvm_debug_set_abc_source_breakpoint`](../include/flashvm/source_debug.h#L63) с теми
же путём и строкой и значением `enabled`, равным нулю.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) подтверждает установку. Неверный контекст, путь, строка, длина
или условие дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Ошибка выделения памяти даёт
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Неудачная замена сохраняет прежнюю точку.

## Выражения

Допускаются имена из текущего кадра ABC, `this`, десятичные числа,
строки в кавычках, булевы значения, `null` и `undefined`. Путь к
данным может включать `.property` и `[index]` с десятичным индексом.
Операторы сравнения включают `==`, `!=`, `<`, `<=`, `>` и `>=`.
Условия объединяются операторами `!`, `&&`, `||` и скобками.
Сравнения учитывают тип, упорядочивание применяется к числам. Вычисление
читает существующие данные без выполнения скрипта, вызова аксессоров и
приведения операндов. У авторских объектов ABC доступны объявленные
открытые поля, хранящие значение напрямую. Поля с живыми ячейками
недоступны. Недоступный операнд может помешать совпадению.

`doubled == 12 && input == 6 && this.debugGuard == 7` проверяется на размеченной строке до
выполнения её инструкций. `$return == 12 && input == 6` проверяется на
команде возврата, связанной с этой строкой. Значение `$return` имеет
объявленный тип результата метода. Шаг и пауза действуют независимо от
условия. Оба режима исполнения используют одну проверку.

[Объявление](../include/flashvm/source_debug.h) · [Проверка точки](../src/jit/breakpoint.cpp) ·
[Проверка условий строки и возврата](../tests/avm2_source_debug.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:368](../src/core/runtime.hpp#L368) |
| `fvm_debug_set_abc_source_breakpoint` | function | [include/flashvm/source_debug.h:63](../include/flashvm/source_debug.h#L63) |
| `fvm_debug_set_abc_source_condition` | function | [include/flashvm/source_debug.h:75](../include/flashvm/source_debug.h#L75) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
