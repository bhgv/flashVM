# fvm_scene3d_clip_relative_pose

[Русский](FVM_SCENE3D_CLIP_RELATIVE_POSE.ru.md) · [Guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Purpose

Map source-local coordinates into target-local coordinates using both live
ancestor chains. Multiply the inverse target world matrix by the source world
matrix. Include scrollRect origins as in world_pose; do not apply camera
projection or clipping.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_relative_pose(FVM_Context *context, FVM_Object *source,
                                        FVM_Object *target, FVM_Scene3DMatrix *out,
                                        int *source_has_pose);
```

[Declaration](../include/flashvm/scene3d.h#L266) · [Implementation](../src/capi/scene3d_clip.cpp#L344)

FlashVM library, C89 ABI since 0.2509.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live owner context. |
| source | Retained native source clip. |
| target | Retained native target clip of the same context. |
| out | Writable column-major binary32 matrix, XYZ translation in pixels. |
| source_has_pose | Separate writable int: 1 when source or any ancestor has an authored pose, 0 otherwise. |

## Result, errors and ownership

[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes both outputs. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) means invalid/foreign
clip, singular target, nonfinite coefficients, cyclic or overlong ancestry.
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) and script coercion failures may propagate from affine reads.
Every failure preserves outputs. The call runs synchronously on the owner
thread without GPU wait. Nonoverlapping outputs are owned by the caller;
a GC barrier protects both chains. Affine reads can invoke script, so this is
not an immutable graph snapshot. Callback side effects are not rolled back.

## Example and limits

The [C89 tutorial](../examples/embedding/scene3d_clip/main.c) returns translation
(5,7,0) for a child relative to its parent, despite the parent's Z=100.
The target may be 2D; both poses share the mathematical world space.
Mixed Stage/Loader policy, pixel projection and exact Player parity remain
unaccepted. A zero flag still returns a C matrix; the AS3 adapter returns null
when no spatial ancestor exists.

## See also

[world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.md) · [Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md)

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
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:266](../include/flashvm/scene3d.h#L266) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
