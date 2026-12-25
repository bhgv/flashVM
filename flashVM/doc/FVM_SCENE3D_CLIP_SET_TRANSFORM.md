# fvm_scene3d_clip_set_transform

[Русский](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) · [Guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Purpose

Atomically switch a native clip between a spatial pose and an affine transform.
Unlike the numeric-only set_pose, supplying matrix also synchronizes the six
XY affine coefficients (xx, yx, xy, yy and translation x/y) with the existing
2D display state. Camera projection is not applied.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_transform(FVM_Context *context, FVM_Object *clip,
                                        const FVM_Affine *affine,
                                        const FVM_Scene3DMatrix *matrix);
```

[Declaration](../include/flashvm/scene3d.h#L139) · [Implementation](../src/capi/scene3d_clip_binding.cpp#L223)

FlashVM library, C89 ABI since 0.2509; no graphics backend required.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live VM context on its owner thread. |
| clip | Retained native clip belonging to context. |
| affine | Optional finite double-precision affine matrix in pixels. When non-null, matrix must be null; install affine and clear the pose. |
| matrix | Optional finite column-major binary32 Matrix3D, XYZ translation in pixels. When non-null, affine must be null; store a copied pose and XY fallback. |

Both null clears the pose while preserving the current affine. Both non-null is invalid.

## Result, errors and ownership

[`FVM_OK`](../include/flashvm/flashvm.h#L44) commits the mode change. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) means bad pointers, foreign
clip, nonfinite coefficients or both inputs supplied. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) means
snapshot or map allocation failed. Failure preserves both previous transforms.
The caller retains both input buffers; the managed snapshot is VM-owned. The
native barrier protects the previous managed value during rollback. The call
is synchronous on the owner thread, without script callback, device wait or
frame update request. A host separately requests a refresh when required.

## Example

The [runnable tutorial](../examples/embedding/scene3d_clip/main.c) uses X=50, Y=20,
Z=100, verifies the XY fallback, then restores affine (10,20).
The [allocation regression](../tests/avm2_scene3d_clip.cpp) sweeps allocation
boundaries for initial assignment, replacement and returning to 2D.

Subsequent DisplayObject scalar changes and projected rasterization are not
yet synchronized. The XY fallback must not be used as a perspective projection.

## See also

[set_pose](FVM_SCENE3D_CLIP_SET_POSE.md) · [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md)


Since 0.2511 successful replacement or clearing detaches the previous live Matrix3D.
See [live attachments](SCENE3D_CLIP.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:139](../include/flashvm/scene3d.h#L139) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
