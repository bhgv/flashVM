# fvm_scene3d_clip_stage_to_local

[Русский](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md) · [Spatial geometry](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) · [C89 tutorial](../examples/embedding/scene3d_input/README.md)

Map a Stage point into local pixels of a native clip. For a spatial ancestry, use the common world/camera snapshot and intersect its ray with local z=0. A fully flat chain uses the original double-precision input arithmetic order.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_stage_to_local(FVM_Context *context, FVM_Object *clip,
                                           double x, double y, double *out_x, double *out_y);
```

[Declaration](../include/flashvm/scene3d.h#L536) · [Implementation](../src/capi/scene3d_input.cpp#L27) · [Native regression](../tests/avm2_scene3d_hit.cpp)

| Parameter | Contract |
|---|---|
| context, clip | Live owner context and retained clip; owner thread. |
| x, y | Finite logical Stage pixels. |
| out_x, out_y | Distinct non-null writable double pointers. |

[FVM_OK](../include/flashvm/flashvm.h#L44) writes two finite coordinates. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) denotes a hidden, collapsed or numerically unsafe inverse intersection. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) denotes bad arguments/owner/state. Other errors propagate. Outputs remain unchanged on failure. Property reads may invoke callbacks; a native barrier protects GC state. Pointers are not retained.

For MouseEvent the AS3 adapter maps NOT_FOUND to NaN. This function does not apply masks or pick a target; it is coordinate geometry.

[Own shape query](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) · [AS3 input](AVM2_SPATIAL_INPUT.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_stage_to_local` | function | [include/flashvm/scene3d.h:536](../include/flashvm/scene3d.h#L536) |
<!-- source-links:end -->
