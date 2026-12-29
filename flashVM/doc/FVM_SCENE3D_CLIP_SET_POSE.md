# fvm_scene3d_clip_set_pose

[Русский](FVM_SCENE3D_CLIP_SET_POSE.ru.md) · [Guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Set or clear an authored spatial pose

Copy a spatial matrix into the native clip's traced private state. Pass a null matrix pointer to clear the explicit snapshot and use the current affine pose in subsequent world queries. Copying permits the original matrix to be changed or discarded immediately.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_pose(FVM_Context *context, FVM_Object *clip,
                                           const FVM_Scene3DMatrix *matrix);
```

[Declaration](../include/flashvm/scene3d.h#L99) · [Implementation](../src/capi/scene3d_clip_binding.cpp#L243)

FlashVM library, since 0.2508, C89 ABI; no graphics backend required.

## Parameters

| Parameter | Contract |
|---|---|
| context | Non-null live [`FVM_Context`](../src/core/runtime.hpp#L380) on its owner thread. |
| clip | Live retained native clip belonging to that context. |
| matrix | Readable [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) with all sixteen coefficients finite, in column order. Null clears the pose; no other argument may be null. |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means the snapshot was published or cleared. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers invalid context/clip, foreign objects and nonfinite coefficients. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) covers failed snapshot allocation or publication. All failures leave the preceding pose unchanged. Clearing a missing pose succeeds.

## Ownership, threads and lifetime

The caller retains the live clip until return and while it holds its pointer. Do not call on a foreign thread. A native barrier protects managed objects during the operation. Mutation allocates managed state when setting a matrix. Clearing removes the private edge; collection may reclaim the unreachable snapshot later. No script getter, setter, callback, render request or wait is performed.

## Example and limits

The tutorial sets root depth to 100 and later clears the pose using a null pointer. The child world query changes from has_pose=1 to has_pose=0.

The independent numeric API does not change the legacy affine renderer or pointer dispatch. Since 0.2509 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) reads this pose; [set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) additionally synchronizes XY. Complete Stage behavior and pose serialization remain open.

## See also

[get_pose](FVM_SCENE3D_CLIP_GET_POSE.md) · [world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.md)


Since 0.2511 successful replacement or clearing detaches the previous live Matrix3D.
See [live attachments](SCENE3D_CLIP.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
