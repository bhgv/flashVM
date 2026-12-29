# fvm_stage_video_attach_camera

[Русский](FVM_STAGE_VIDEO_ATTACH_CAMERA.ru.md) · [Guide](STAGE_VIDEO_PLANES.md) · [Camera source](AVM1_CAMERA.md) · [Example](../examples/actionscript/swf11_stage_video_objects/README.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_attach_camera(FVM_Context *context, unsigned int index, FVM_Object *camera);
```

On the owner thread, bind index in [0,count) to the currently registered, same-context Camera. Passing null detaches either Camera or NetStream. Obtain the object from the existing Camera registration (fvm_get_global(context, "Camera", ...) and fvm_object_call on get, as demonstrated in the [C90 example](../examples/embedding/stage_video/README.md)), not a script-supplied pointer or arbitrary resource. Reattachment of the same authorized object is a no-op; placement and pan/zoom survive source changes. The first attachment copies the cached local preview; multiple planes share the same source snapshot. No new capture, device permission, network access or script callback is triggered by attachment.

[fvm_avm1_camera_frame](AVM1_CAMERA.md) publishes already accepted host RGBA frames to the same plane table. Muting clears the picture while keeping the attachment. Host revocation/replacement via [fvm_avm1_set_camera_source](../include/flashvm/avm1_camera.h#L34) detaches all planes using the old object; a new grant never implicitly reattaches. Reusing the revoked object is rejected. Read [fvm_stage_video_info](FVM_STAGE_VIDEO_INFO.md) for picture status and dimensions.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44): accepted; check frame_status separately for snapshot errors. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context, index, lifecycle or source, state unchanged. [FVM_ERROR](../include/flashvm/flashvm.h#L45): internal source-slot invariant violated (not expected for a valid call).

```c
fvm_stage_video_attach_camera(context, 0, camera);
fvm_stage_video_attach_camera(context, 0, 0);
```

Trusted native host only, synchronous, outside GC/release/teardown. Includes no physical camera implementation. [Implementation](../src/capi/stage_video_c.cpp).

[Guest FP11.4 AS3 adapter](AVM2_STAGE_VIDEO_ATTACH_CAMERA.md) calls this owner API after checking profile admission.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_frame` | function | [include/flashvm/avm1_camera.h:60](../include/flashvm/avm1_camera.h#L60) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_get_global` | function | [include/flashvm/value.h:125](../include/flashvm/value.h#L125) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../include/flashvm/value.h#L184) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_attach_camera` | function | [include/flashvm/stage_video.h:93](../include/flashvm/stage_video.h#L93) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:144](../include/flashvm/stage_video.h#L144) |
<!-- source-links:end -->
