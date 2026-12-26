# fvm_scene3d_clip_hit_own_shape

[Русский](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) · [Shape geometry](FVM_SCENE3D_CLIP_HIT_SHAPE.md) · [C89 tutorial](../examples/embedding/scene3d_input/README.md)

Test the clip's own painted paths at a Stage point using its spatial plane when present. Unlike hit_shape, this does not traverse descendants or apply external masks: the target traversal handles those. Includes own scrollRect, ordinary fills and strokes. Flat chains retain the previous path.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_hit_own_shape(FVM_Context *context, FVM_Object *clip,
                                           double x, double y, int *out);
```

[Declaration](../include/flashvm/scene3d.h#L524) · [Implementation](../src/capi/scene3d_hit.cpp#L57) · [Native regression](../tests/avm2_scene3d_hit.cpp)

| Parameter | Contract |
|---|---|
| context, clip | Live context and retained same-owner clip, owner thread. |
| x, y | Finite logical Stage pixels. |
| out | Non-null writable int. |

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes 1 for a hit or 0 for a miss, including a hidden plane or empty paths. Wrong owner, pointers, numbers or graph give [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Allocation and property-read errors propagate without updating out. Native GC barrier protects scene state; callback side effects are not rolled back.

This is a target-selection building block, not raster pixel readback. Screen-dependent strokes, Scale9, buttons, text/bitmap and effects require separate validation.

[Input coordinate conversion](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md) · [AS3 input](AVM2_SPATIAL_INPUT.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_hit_own_shape` | function | [include/flashvm/scene3d.h:524](../include/flashvm/scene3d.h#L524) |
<!-- source-links:end -->
