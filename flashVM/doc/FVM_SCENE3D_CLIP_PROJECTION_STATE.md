# fvm_scene3d_clip_projection_state

[Русский](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) · [Guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_points/README.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_projection_state(FVM_Context *context, FVM_Object *clip,
                                           int require_pose, FVM_Scene3DMatrix *world,
                                           FVM_Scene3DCamera *camera);
```

[Declaration](../include/flashvm/scene3d.h#L348) · [Implementation](../src/capi/scene3d_clip.cpp#L311)

FlashVM library, since 0.2516, C89 ABI. Shared by interpreter and CPU JIT; no GPU or window required.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live owner context, current owner thread. |
| clip | Retained native clip or Stage; not a class prototype. |
| require_pose | 1: use the spatial path only when the clip or an ancestor has an authored pose. 0: also prepare an affine chain for an explicitly 3D point. Other values are invalid. |
| world | Writable caller-owned homogeneous matrix, column-major binary32. |
| camera | Writable caller-owned camera (stage-pixel center and focal length). Must not overlap world. |

The world matrix uses the native parent chain and scrollRect content offsets. The nearest local camera is sampled in the same traversal; ordinary absence falls through to its ancestors. Detached chains without a camera use the default field of view and authored stage extent (500×500 without a SWF). The center is in stage pixels. In noScale mode the focal length uses the host width when present, as with attached non-Stage cameras.

## Results and errors

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): both snapshots published.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): with require_pose=1, no authored pose. Both outputs are unchanged and the affine getters have not been called. Choose the exact existing binary64 affine path if working with ordinary 2D coordinates.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid owner/clip/mode/ancestry or nonfinite transform/projection. No partial output.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) or guest property error: propagated, outputs unchanged. Guest side effects during affine coercion are not reversed.

Caller storage remains valid after return independently of the managed objects. The caller retains the clip; native barrier prevents collector reentry. A callback can alter the tree as it is sampled, so this is not an immutable snapshot across reentrant script mutations. No script-visible objects or pose are created. No device wait.

## Use

```c
FVM_Scene3DMatrix world;
FVM_Scene3DCamera camera;
double screen_x, screen_y, local_x, local_y;
FVM_Result status = fvm_scene3d_clip_projection_state(context, clip, 1, &world, &camera);
if (status == FVM_OK &&
    fvm_scene3d_project(&world, &camera, 40, -20, 0, &screen_x, &screen_y) == FVM_OK)
{
    status = fvm_scene3d_unproject(&world, &camera, screen_x, screen_y, &local_x, &local_y);
}
```

[Complete tutorial](../examples/embedding/scene3d_points/README.md). [C projection](FVM_SCENE3D_PROJECT.md) and [inverse plane](FVM_SCENE3D_UNPROJECT.md) validate finite results, reject hidden/degenerate intersections and do not clip at stage edges.

## Limits

This is geometry-query support: projected rasterization, mask clipping, bounds, hit testing and input routing are not enabled by this call. The default camera on detached chains and invalid-ray AS3 result policy need independent Flash numeric traces. Do not treat the current analytic tests as full Player 10 compatibility.


Since 0.2518 [spatial shape hits](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) use the [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) and prepared plane. Fill paths, ordinary strokes, mask admission and scrollRect queries are supported. Exact projected object bounds, screen-dependent strokes, perspective rasterization and actual input remain open.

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
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
