# fvm_scene3d_clip_world_pose

[Русский](FVM_SCENE3D_CLIP_WORLD_POSE.ru.md) · [Guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Compose the live native world pose

Follow the physical native parent chain from clip, multiplying local transforms in parent-times-child order. An authored spatial matrix overrides that node's affine transform; absent a pose, use the existing affine path. Apply each scrollRect content offset in node-local coordinates. This returns a homogeneous matrix without camera projection or clipping.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_world_pose(FVM_Context *context, FVM_Object *clip,
                                             FVM_Scene3DMatrix *out, int *has_pose);
```

[Declaration](../include/flashvm/scene3d.h#L121) · [Implementation](../src/capi/scene3d_clip.cpp#L303)

FlashVM library, since 0.2508, C89 ABI; no graphics backend required.

## Parameters

| Parameter | Contract |
|---|---|
| context | Non-null live [`FVM_Context`](../src/core/runtime.hpp#L373) on its owner thread. |
| clip | Live retained native clip belonging to that context. |
| out | Writable [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) for the composed transform in binary32. |
| has_pose | Writable int distinct from out storage. Receives 1 if any visited node has explicit pose and 0 otherwise. |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes both outputs. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers invalid/foreign pointers or ancestry, excess ancestry depth (1024 nodes), cycles and nonfinite/overflowed transform results. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) and errors from ordinary affine property conversions can propagate, including [`FVM_EXCEPTION`](../include/flashvm/flashvm.h#L50). Every failure preserves both output values; effects of script callbacks are not rolled back.

## Ownership, threads and lifetime

The caller retains the live clip until return and while it holds its pointer. Do not call on a foreign thread. A native barrier protects managed objects during the operation. The outputs are caller-owned snapshots. Reading an ordinary affine node can execute property conversion code or allocate internal storage, so this is not an immutable graph snapshot across reentrant changes. No explicit wait on a device is performed. The native barrier prevents collection during the traversal.

## Example and limits

The tutorial reads a child of a translated spatial parent, projects the point, clears the parent pose and repeats. Use the numeric API to apply a camera to the world matrix. A zero flag allows the caller to choose the original double-precision affine route.

The independent numeric API does not change the legacy affine renderer or pointer dispatch. Since 0.2509 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) reads this pose; [set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) additionally synchronizes XY. Complete Stage behavior and pose serialization remain open.

## See also

[set_pose](FVM_SCENE3D_CLIP_SET_POSE.md) · [get_pose](FVM_SCENE3D_CLIP_GET_POSE.md)

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization, bounds and hit testing are not yet enabled.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_EXCEPTION` | enum constant | [include/flashvm/flashvm.h:50](../include/flashvm/flashvm.h#L50) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
