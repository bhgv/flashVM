# fvm_host_stage_transform

[English](FVM_HOST_STAGE_TRANSFORM.md) · [Хост](HOST_BACKENDS.ru.md)

```c
#include "flashvm/host.h"
FVM_Result fvm_host_stage_transform(const FVM_StageLayout *layout,
    double origin_x, double origin_y, unsigned int logical_width, unsigned int logical_height,
    unsigned int output_width, unsigned int output_height, FVM_Affine *out);
```

Создаёт матрицу из мировых координат Stage в координаты хоста. С версии
0.2834 для всех SWF. Нет выделения памяти, доступа к VM, callback, отсечения
или изменения Stage. Любой поток при стабильных входных данных.

| Аргумент | Назначение |
| --- | --- |
| layout | Заимствованный результат [fvm_stage_get_layout](../include/flashvm/stage.h#L68) со смещениями в логических пикселях и положительными масштабами. |
| origin_x, origin_y | Конечные авторские координаты начала области с учётом обрезки. |
| logical_width, logical_height | Положительные логические размеры окна для размещения. |
| output_width, output_height | Положительные фактические размеры в нужных единицах вывода. |
| out | Записываемая матрица вызывающего. Для попаданий передайте в [fvm_host_pointer_to_world](../include/flashvm/host.h#L49). |

Для каждой оси координата хоста равна
`(offset + (world - origin) * scale) * output / logical`.
После масштабирования используйте измеренные размеры с округлением по каждой оси.
Для событий в логических координатах окна задайте output равным logical.
Повторно умножать на DPI не нужно. [`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует матрицу. Нулевые указатели
или размеры, неконечные значения, неположительный масштаб, непредставимый или
вырожденный результат дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) с сохранением прежней матрицы.

```c
FVM_StageLayout layout = {80, 40, 1.6, 1.6, FVM_STAGE_SHOW_ALL, 1};
FVM_Affine map;
double x, y;
if (fvm_host_stage_transform(&layout, 0, 0, 320, 200, 400, 250, &map) == FVM_OK)
{
    /* Device (120, 90) -> world (10, 20). */
    fvm_host_pointer_to_world(&map, 120, 90, &x, &y);
}
```

[host.h](../include/flashvm/host.h) · [host.cpp](../src/capi/host.cpp) ·
[Stage](../include/flashvm/stage.h) · [C89](../examples/frontends/headless/README.md) ·
[SWF26](SWF26_SUBSET.ru.md#zoom)

[fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.ru.md) · [Stage3D HiDPI / zoom](SWF29_SUBSET.ru.md#scale).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `fvm_host_pointer_to_world` | function | [include/flashvm/host.h:49](../include/flashvm/host.h#L49) |
| `fvm_host_stage_transform` | function | [include/flashvm/host.h:38](../include/flashvm/host.h#L38) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_get_layout` | function | [include/flashvm/stage.h:68](../include/flashvm/stage.h#L68) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
| `FVM_STAGE_SHOW_ALL` | enum constant | [include/flashvm/stage.h:23](../include/flashvm/stage.h#L23) |
| `FVM_StageLayout` | struct | [include/flashvm/stage.h:29](../include/flashvm/stage.h#L29) |
<!-- source-links:end -->
