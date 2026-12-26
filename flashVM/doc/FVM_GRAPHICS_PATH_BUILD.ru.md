# fvm_graphics_path_build

[English](FVM_GRAPHICS_PATH_BUILD.md) · [API сохраняемого клипа](FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md) · [Урок C89](../examples/embedding/graphics_path/README.ru.md)

[Добавление в живые векторы](FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md)

## Назначение

Декодировать поток команд Graphics SWF 10 в новый редактируемый нативный путь без VM и растеризатора. Кубические команды требуют SWF 13 или новее. Координаты — локальные пиксели, не твипы.

```c
#include <flashvm/graphics_path.h>

FVM_Result fvm_graphics_path_build(
    const long *commands, size_t command_count,
    const double *coordinates, size_t coordinate_count,
    double pen_x, double pen_y, unsigned int swf_version,
    FVM_Path **out);
```

[Объявление](../include/flashvm/graphics_path.h#L37) · [Реализация](../src/capi/graphics_path.cpp#L65) · [Численная регрессия](../tests/avm2_graphics_path.cpp)

## Параметры

| Параметр | Назначение |
|---|---|
| commands, command_count | Заимствованный непрерывный массив селекторов; максимум 65 535. Null только при нулевом размере. |
| coordinates, coordinate_count | Заимствованный массив double; точное число потребляемых координат; максимум 393 210. Null только при нулевом размере. |
| pen_x, pen_y | Начальное положение пера, если первая действующая команда не MOVE_TO. |
| swf_version | Версия контейнера, не ниже 10. |
| out | Ненулевой адрес выходного указателя на путь. |

Селекторы из [graphics_path.h](../include/flashvm/graphics_path.h):

| Селектор | Значение | Потребляемые данные |
|---|---:|---|
| NO_OP | 0 | нет |
| MOVE_TO | 1 | x, y |
| LINE_TO | 2 | x, y |
| CURVE_TO | 3 | контрольная пара; конечная пара |
| WIDE_MOVE_TO | 4 | игнорируемая пара; x, y |
| WIDE_LINE_TO | 5 | игнорируемая пара; x, y |
| CUBIC_CURVE_TO | 6 | две контрольные пары; конечная пара (SWF 13+) |

Используемые координаты и начальное перо должны быть конечными и находиться в диапазоне ±1 000 000. Игнорируемые пары могут быть неконечными. При необходимости добавляется начальный неявный MOVE. Пустой поток даёт пустой путь. Правило заливки не хранится в самом пути.

## Результат и владение

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): out получает новый независимый путь; освободить через [`fvm_path_destroy`](../include/flashvm/path.h#L64). Старое значение out не освобождается.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный селектор, размер, null или используемая координата.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): SWF ниже 10 либо кубический селектор при SWF ниже 13.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): ошибка выделения памяти.

При любой ошибке выходной указатель и входные массивы остаются неизменными. Вызов синхронный; буферы принадлежат вызывающему. Точная длина и ограничение координат — политика проверки FlashVM; поведение исторического Adobe Player на произвольных некорректных потоках не сертифицировано.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_path_build` | function | [include/flashvm/graphics_path.h:37](../include/flashvm/graphics_path.h#L37) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../include/flashvm/path.h#L64) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
