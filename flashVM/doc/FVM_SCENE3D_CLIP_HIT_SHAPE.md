# fvm_scene3d_clip_hit_shape

[Русский](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) · [Clip guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_hit/README.md)

## Query native painted geometry at a Stage pixel

Evaluate a shape test using the clip and its descendants. For each node in a spatial ancestry, sample the world/camera state, prepare its local z=0 plane and intersect the Stage ray. Test fills and normal positive-width strokes with the existing local path geometry. A wholly affine chain retains the existing double-precision world path. Script masks, timeline mask admission and half-open scrollRect viewports propagate the same spatial query policy. A hidden or collapsed local plane does not preclude a separately transformed descendant hit.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_hit_shape(FVM_Context *context, FVM_Object *clip,
                                     double x, double y, int *out);
```

[Declaration](../include/flashvm/scene3d.h#L445) · [C ABI implementation](../src/capi/scene3d_hit.cpp#L49) · [Prepared point helper](../src/standard/movieclip_spatial_hit.inc) · [Native traversal](../src/standard/movieclip.cpp)

FlashVM library, C89 ABI, C++98 core, since 0.2518. No graphics device.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live owner context, owner thread. |
| clip | Retained same-context native display object or Stage. |
| x, y | Finite Stage pixel coordinates, not physical viewport/device pixels. |
| out | Non-null writable int; receives 0 (miss) or 1 (hit). |

## Result and errors

- [FVM_OK](../include/flashvm/flashvm.h#L44): publish 0 or 1. Hidden or collapsed local plane is a miss.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid pointer, owner/state, nonfinite query coordinates or invalid graph.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) or a property read/callback failure: propagated without updating out.

All errors preserve out; explicit guest callback side effects are not rolled back.

## Ownership and GC

The caller retains the clip during the call. A native barrier protects scene state across property reads and allocations; those reads can invoke guest code. The function retains no caller pointer or numeric output. A live tree traversal is not a frozen graph snapshot across reentrant mutation.

## Scope and example

Positive-width, normal-scale non-hinted strokes and path fills use local geometry. Hairlines, pixelHinting and non-normal stroke modes retain the previous affine stroke path as an interim approximation. Spatial Scale9 deformation, text/bitmap-specific hits, geometry bounds, alpha/effects, projected rasterization and pointer dispatch are not certified by this operation. There is no depth-buffer occlusion test; the result tests painted geometry, not visible device pixels.

The [C89 tutorial](../examples/embedding/scene3d_hit/README.md) uses the same two Stage points before and after projection. [AS3 reference](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) describes the version gate and Boolean shape query.


For interactive target selection use [own paths](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) with separate mask admission; for local pointer coordinates use [ray conversion](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md).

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
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_hit_shape` | function | [include/flashvm/scene3d.h:445](../include/flashvm/scene3d.h#L445) |
<!-- source-links:end -->
