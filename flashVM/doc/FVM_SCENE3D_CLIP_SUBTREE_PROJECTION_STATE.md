# fvm_scene3d_clip_subtree_projection_state

[Русский](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.ru.md) · [Native clip geometry](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_subtree_projection_state(
    FVM_Context *context, FVM_Object *clip, FVM_Object *root,
    int require_pose, FVM_Scene3DMatrix *world, FVM_Scene3DCamera *camera);
```

[Declaration](../include/flashvm/scene3d.h#L640) · [Implementation](../src/capi/scene3d_clip.cpp#L372)

FlashVM library, C89 ABI. No window or GPU is necessary. Use this function when the requested view starts at a drawing source rather than at Stage, for example AVM2 BitmapData.draw.

## Parameters and behavior

| Parameter | Contract |
|---|---|
| context | Live owner context, current owner thread. |
| clip | Retained native clip or Stage whose content is to be projected. |
| root | Retained clip or Stage equal to clip or one of its physical native ancestors; not a prototype. |
| require_pose | 1: require at least one explicitly authored spatial pose strictly below root; 0: also allow a flat subtree. |
| world | Writable caller-owned, column-major binary32 homogeneous matrix. |
| camera | Writable caller-owned camera with center and focal length in logical view pixels; must not overlap world. |

The operation composes each descendant pose toward root, preserving scrollRect content offsets (including that of root). It does not include root's authored affine or Matrix3D or any ancestor above root. It never needs the inverse of root's pose, even for a singular root matrix. The nearest local camera from clip through root inclusive wins. If none exists, the regular default camera policy of [fvm_scene3d_clip_projection_state](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) applies; cameras outside the subtree are not used.

## Results and errors

- [FVM_OK](../include/flashvm/flashvm.h#L44): both snapshots written.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): require_pose=1 and no spatial pose below root. Outputs are unchanged; no affine getter is called. The caller can continue through its affine path.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid object/context, prototype, output pointer, mode, ancestry or nonfinite transform/projection. Outputs unchanged.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) or guest property error: propagated without partial output.

The caller retains both handles. No script-visible objects or authored poses are created; results are independent value copies. A native barrier protects managed objects during traversal; affine coercions may execute guest code and mutate the tree. Reentrant side effects are not reverted. The call neither waits for a device nor establishes an immutable snapshot across guest callbacks.

## Example

```c
FVM_Scene3DMatrix basis;
FVM_Scene3DCamera camera;
double x, y;
FVM_Result result = fvm_scene3d_clip_subtree_projection_state(
    context, child, draw_root, 1, &basis, &camera);
if (result == FVM_OK)
{
    result = fvm_scene3d_project(&basis, &camera, 20, 10, 0, &x, &y);
}
```

[Runnable C89 clip tutorial](../examples/embedding/scene3d_clip/README.md) demonstrates the flat (NOT_FOUND) and explicit snapshot cases. For Stage coordinates use the unbounded [projection query](FVM_SCENE3D_CLIP_PROJECTION_STATE.md). For inverse mapping, use [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.md).

## Boundaries

This is a geometry query, not a raster command: it does not apply the output affine, clip against a destination, or sample pixels. The camera policy for drawing a source is FlashVM's current bounded implementation, not independently established Flash Player behavior. See [spatial rendering](AVM2_SPATIAL_RENDER.md) and [ActionScript tutorial](../examples/actionscript/swf10_spatial_bitmap_draw/README.md) for supported draw cases.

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
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_projection_state` | function | [include/flashvm/scene3d.h:348](../include/flashvm/scene3d.h#L348) |
| `fvm_scene3d_clip_subtree_projection_state` | function | [include/flashvm/scene3d.h:640](../include/flashvm/scene3d.h#L640) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
