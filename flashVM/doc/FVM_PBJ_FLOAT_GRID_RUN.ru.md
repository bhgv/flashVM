# fvm_pbj_float_grid_run

[English](FVM_PBJ_FLOAT_GRID_RUN.md) · [Контракт сетки](PBJ_GRID.ru.md)

```c
#include "flashvm/pbj_grid.h"
FVM_Result fvm_pbj_float_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *opaque,
    size_t *completed);
```

- plan: живой неизменяемый float-план; grid: положительные ширина и высота, необязательный индекс координат (или [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13)), начало и шаг.
- input_count/output_count: точное число ячеек. Координаты занимают две соседние входные ячейки. input может быть NULL только при input_count == 0; output обязателен.
- poll: необязательный callback до отсчёта, получает opaque, количество завершённых отсчётов и общее число. [FVM_OK](../include/flashvm/flashvm.h#L44) продолжает, ошибка останавливает. Не изменять и не освобождать plan, grid и буферы в callback.
- completed: необязательное число завершённых отсчётов (не ячеек), неизменно при неверной геометрии/количестве. Не пересекать вход или выход.
- Результат: [FVM_OK](../include/flashvm/flashvm.h#L44) при полном завершении; неверный аргумент для размеров/количества, иначе числовая ошибка или отказ callback. Префикс выхода записывается по отсчётам, остаток неизменен. Для транзакции всей цели использовать частный буфер.

[Исходник регрессии](../tests/pbj_grid.c) · [Исполняемый пример](../examples/embedding/pbj_grid/main.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_float_grid_run` | function | [include/flashvm/pbj_grid.h:57](../include/flashvm/pbj_grid.h#L57) |
| `FVM_PBJ_GRID_NO_COORDINATE` | macro / define | [include/flashvm/pbj_grid.h:13](../include/flashvm/pbj_grid.h#L13) |
| `FVM_PbjFloatGrid` | struct | [include/flashvm/pbj_grid.h:21](../include/flashvm/pbj_grid.h#L21) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
