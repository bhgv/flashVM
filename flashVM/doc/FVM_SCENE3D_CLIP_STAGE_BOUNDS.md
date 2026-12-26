# fvm_scene3d_clip_stage_bounds

[Русский](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) · [Clip guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_bounds/README.md)

## Purpose

Union the clip and descendant bounds in logical Stage pixels. Project each spatial node's local geometry envelopes separately using its nearest camera and live ancestry pose. A fully flat chain keeps the original double affine path.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_stage_bounds(FVM_Context *context, FVM_Object *clip, int stroke,
                                         FVM_PathBounds *out, int *has_geometry);
```

[Declaration](../include/flashvm/scene3d.h#L477) · [C ABI implementation](../src/capi/scene3d_bounds.cpp#L13) · [Native regression](../tests/avm2_scene3d_bounds.cpp)

FlashVM library; C89 ABI, C++98 core; since 0.2519. No graphics device required.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live owner context; owner thread. |
| clip | Retained same-context native clip/Stage. |
| stroke | 0 excludes stroke width; 1 includes its local envelope. |
| out, has_geometry | Non-null writable non-overlapping pointers; [FVM_PathBounds](../include/flashvm/path.h#L50) and int. |

## Result and ownership

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes bounds (x_min, y_min, x_max, y_max) and 1 for present visible geometry; absent or wholly hidden geometry publishes zeros and 0. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) denotes bad arguments, foreign object, invalid tree or an eye-plane crossing (not a finite envelope without clipping). [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) and callback failures propagate without updating either output. A native GC barrier protects scene state across property reads; explicit callback side effects are not rolled back.

## Scope

Curved paths and tilted stroke envelopes are conservative: project the local AABB rather than exact rational-curve extrema. scrollRect retains the existing rectangle semantics. Hairlines, non-normal stroke modes, pixel hinting, Scale9, masks, effects and exact visible raster bounds are not certified. This is a geometry query, not depth-buffer occlusion.

[Numeric forward bound](FVM_SCENE3D_PROJECT_BOUNDS.md) · [AS3 API](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) · [Shape hit](FVM_SCENE3D_CLIP_HIT_SHAPE.md)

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
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_stage_bounds` | function | [include/flashvm/scene3d.h:477](../include/flashvm/scene3d.h#L477) |
<!-- source-links:end -->
