# fvm_scene3d_clip_get_pose

[Русский](FVM_SCENE3D_CLIP_GET_POSE.ru.md) · [Guide](SCENE3D_CLIP.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Get an independent authored pose

Copy the clip's explicitly stored matrix to caller-owned storage. It returns only the authored matrix; no ancestor transform or scrollRect is applied. Use the world query to include those and the affine fallback.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_pose(FVM_Context *context, FVM_Object *clip,
                                           FVM_Scene3DMatrix *out);
```

[Declaration](../include/flashvm/scene3d.h#L107) · [Implementation](../src/capi/scene3d_clip.cpp#L116)

FlashVM library, since 0.2508, C89 ABI; no graphics backend required.

## Parameters

| Parameter | Contract |
|---|---|
| context | Non-null live [`FVM_Context`](../src/core/runtime.hpp#L373) on its owner thread. |
| clip | Live retained native clip belonging to that context. |
| out | Writable [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21). On success receives all sixteen binary32 coefficients, with no pointer to managed data. |

## Result and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means the copy was written. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means no explicit pose; out is unchanged. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) means invalid/foreign clip, null arguments or an invalid private pose record. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) can report internal lookup allocation failure. On any failure out is unchanged.

## Ownership, threads and lifetime

The caller retains the live clip until return and while it holds its pointer. Do not call on a foreign thread. A native barrier protects managed objects during the operation. No returned object, VM callback or device wait. The copied coefficients remain usable after the context is destroyed. Changing out does not update the clip.

## Example and limits

The tutorial reads the pose to verify depth 100 and checks [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) after clearing it.

The independent numeric API does not change the legacy affine renderer or pointer dispatch. Since 0.2509 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) reads this pose; [set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) additionally synchronizes XY. Complete Stage behavior and pose serialization remain open.

## See also

[set_pose](FVM_SCENE3D_CLIP_SET_POSE.md) · [world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.md)


Since 0.2511 numeric reads remain independent copies even for a live object.
See [live attachments](SCENE3D_CLIP.md).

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
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:107](../include/flashvm/scene3d.h#L107) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
