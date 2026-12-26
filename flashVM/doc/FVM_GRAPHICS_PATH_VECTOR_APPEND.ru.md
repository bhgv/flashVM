# fvm_graphics_path_vector_append, fvm_graphics_path_validate_command

[English](FVM_GRAPHICS_PATH_VECTOR_APPEND.md) · [Численный декодер](FVM_GRAPHICS_PATH_BUILD.ru.md) · [Внутренний урок C++98](../examples/embedding/graphics_path_vector/README.ru.md)

## Назначение

Проверка и добавление одного селектора GraphicsPath и его координат в два *живых* типизированных вектора AVM2 без устройства рендера и вызова скрипта. Интерпретатор и JIT могут обращаться к одному C ABI. Это нативная основа GraphicsPath; методы объекта ActionScript данным изменением ещё не публикуются.

```c
#include <flashvm/graphics_path.h>

FVM_Result fvm_graphics_path_validate_command(
    long command, const double *coordinates,
    size_t coordinate_count, unsigned int swf_version);

FVM_Result fvm_graphics_path_vector_append(
    FVM_Context *context, FVM_Object *commands, FVM_Object *data,
    long command, const double *coordinates,
    size_t coordinate_count, unsigned int swf_version);
```

[Объявление проверки](../include/flashvm/graphics_path.h#L59) · [Реализация](../src/capi/graphics_path.cpp#L153) · [Объявление добавления](../include/flashvm/graphics_path.h#L70) · [Реализация](../src/capi/graphics_path_vector.cpp#L68)

## Параметры

| Параметр | Назначение |
|---|---|
| context | Живой контекст-владелец VM, вне сборки/освобождения GC и уничтожения. |
| commands | Удерживаемый корнем точный Vector.&lt;int&gt; того же контекста; не fixed. |
| data | Удерживаемый корнем точный Vector.&lt;Number&gt; того же контекста; fixed допустим только при NO_OP. |
| command | Селектор из [graphics_path.h](../include/flashvm/graphics_path.h). |
| coordinates, coordinate_count | Заимствованный непрерывный массив double, точное число для селектора (0, 2, 4 или 6). NULL допустим только при нулевом размере. |
| swf_version | Версия объявляющего SWF: от 10; кубика — от 13. Это не включает воспроизведение SWF 13. |

Проверка использует те же правила селекторов и координат, что [fvm_graphics_path_build](FVM_GRAPHICS_PATH_BUILD.ru.md). Wide-селекторы сохраняют игнорируемую пару, но не проверяют её значения. Неявного преобразования координат и частичной публикации пути нет.

## Результат и время жизни

- [FVM_OK](../include/flashvm/flashvm.h#L44) — команда и операнды добавлены; идентичность обоих векторов и прежние элементы сохранены. Входной массив можно менять или освобождать. Отдельная проверка не выделяет память и не изменяет объекты.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — ошибочные селектор, число, используемая координата, владелец, тип, fixed или состояние контекста.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — версия не допускает селектор.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — ошибка выделения, настроенный лимит памяти одного вектора или предел команд/координат.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45) — исчерпан общий бюджет исполнения.

Память обоих буферов резервируется до изменения любой логической длины. Ошибка выделения, фиксированная длина или исчерпание работы сохраняют элементы и длины; внутренняя ёмкость и списанный бюджет не откатываются. Векторы удерживает вызывающий, они остаются живыми на время вызова. Использовать на потоке-владельце VM. Прежнее содержимое векторов и winding не проверяются; при рисовании требуется проверка всего потока.

[Регрессия](../tests/avm2_graphics_path_vector.cpp) проверяет точные типы, владельца, fixed, пределы, исчерпание работы, копирование, версии и декодирование после GC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_path_build` | function | [include/flashvm/graphics_path.h:37](../include/flashvm/graphics_path.h#L37) |
| `fvm_graphics_path_validate_command` | function | [include/flashvm/graphics_path.h:59](../include/flashvm/graphics_path.h#L59) |
| `fvm_graphics_path_vector_append` | function | [include/flashvm/graphics_path.h:70](../include/flashvm/graphics_path.h#L70) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
