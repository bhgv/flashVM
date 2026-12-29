# fvm_host_stage_transform

[Русский](FVM_HOST_STAGE_TRANSFORM.ru.md) · [Host guide](HOST_BACKENDS.md)

```c
#include "flashvm/host.h"
FVM_Result fvm_host_stage_transform(const FVM_StageLayout *layout,
    double origin_x, double origin_y, unsigned int logical_width, unsigned int logical_height,
    unsigned int output_width, unsigned int output_height, FVM_Affine *out);
```

Build a world-to-host affine matrix for a Stage frame. Available since
0.2834 for all SWF versions. No allocation, VM access, callbacks, clipping
or implicit changes to the Stage. Safe on any thread with stable inputs.

| Parameter | Meaning |
| --- | --- |
| layout | Borrowed result of [fvm_stage_get_layout](../include/flashvm/stage.h#L68), with offsets in logical pixels and positive scales. |
| origin_x, origin_y | Finite authored world coordinates at the content origin, including a crop if applicable. |
| logical_width, logical_height | Positive logical viewport dimensions used for layout. |
| output_width, output_height | Positive measured extents in the destination coordinate space. |
| out | Writable caller-owned matrix. Use it with [fvm_host_pointer_to_world](../include/flashvm/host.h#L49) for hits. |

For each axis the host coordinate is
`(offset + (world - origin) * scale) * output / logical`.
Use measured dimensions after zoom, including per-axis rounding. For logical
window events use output equal to logical. Do not apply a second DPI multiplier.
[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes the matrix. Null pointers, zero extents, nonfinite values,
nonpositive scales or an unrepresentable or singular result return
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) and preserve the previous matrix.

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
[SWF26](SWF26_SUBSET.md#zoom)

[fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.md) · [Stage3D HiDPI / zoom](SWF29_SUBSET.md#scale).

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
