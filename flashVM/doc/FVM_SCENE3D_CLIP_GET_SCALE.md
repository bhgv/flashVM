# fvm_scene3d_clip_get_scale

[Русский](FVM_SCENE3D_CLIP_GET_SCALE.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_scale(FVM_Context *context, FVM_Object *clip,
                                           unsigned int axis, double *out);
```

[Declaration](../include/flashvm/scene3d.h#L223) · [Implementation](../src/capi/scene3d_clip_binding.cpp#L585)

C89 ABI since 0.2513. Common path for interpreter, JIT and C host.

## Purpose

Read one signed local scale. 1 means 100%. A flat clip returns 1 for Z without promotion; X/Y return [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for the existing affine path.

Reading does not create a live attachment, request redraw or execute guest code.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live context on the owner thread. |
| clip | Retained native clip in this context. |
| axis | [`FVM_SCENE3D_AXIS_X`](../include/flashvm/scene3d.h#L229), [`FVM_SCENE3D_AXIS_Y`](../include/flashvm/scene3d.h#L230), [`FVM_SCENE3D_AXIS_Z`](../include/flashvm/scene3d.h#L231). |
| out | Writable double; unchanged on failure. |

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): operation completed.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): 2D scalar, use the historical affine path.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid pointer, axis, owner, VM state.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): allocation failed; prior state retained.

## Example

```c
double value;
FVM_Result status = fvm_scene3d_clip_get_scale(context, clip,
    FVM_SCENE3D_AXIS_Z, &value);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SCENE3D_AXIS_X` | enum constant | [include/flashvm/scene3d.h:229](../include/flashvm/scene3d.h#L229) |
| `FVM_SCENE3D_AXIS_Y` | enum constant | [include/flashvm/scene3d.h:230](../include/flashvm/scene3d.h#L230) |
| `FVM_SCENE3D_AXIS_Z` | enum constant | [include/flashvm/scene3d.h:231](../include/flashvm/scene3d.h#L231) |
| `fvm_scene3d_clip_get_scale` | function | [include/flashvm/scene3d.h:266](../include/flashvm/scene3d.h#L266) |
<!-- source-links:end -->
