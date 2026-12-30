# fvm_stage_video_info

[Русский](FVM_STAGE_VIDEO_INFO.ru.md) · [Guide](STAGE_VIDEO_PLANES.md) · [Tutorial](../examples/embedding/stage_video/README.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_info(FVM_Context *context, unsigned int index, FVM_StageVideoInfo *out);
```

Read plane index [0,count) into caller-owned out, with out->struct_size initialized to sizeof(*out). revision is nonzero and context-local; placement is a copy. attached is 1 if a NetStream or Camera is retained. frame_status is [FVM_OK](../include/flashvm/flashvm.h#L44) for a current picture, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for no image, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for budget/allocation refusal, or [FVM_ERROR](../include/flashvm/flashvm.h#L45) for invalid decoder output. video_width/video_height are actual source pixels, frame_bytes is exact packed RGBA8 length; all are zero without a frame. No pointer into VM or frame ownership is returned.

context is a live VM context. Owner thread only, outside collection, resource release or destruction. Synchronous, without waiting for a device or calling script. Include flashvm/stage_video.h and link FlashVM.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44): descriptor written, including possibly absent frame. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context/index, output or size; out unchanged.

```c
FVM_StageVideoInfo info;
info.struct_size = sizeof(info);
fvm_stage_video_info(context, 0, &info);
```

Check the returned [FVM_Result](../include/flashvm/flashvm.h#L42); the tutorial provides an entire executable program. Implementation: [stage_video_c.cpp](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:144](../include/flashvm/stage_video.h#L144) |
| `FVM_StageVideoInfo` | struct | [include/flashvm/stage_video.h:49](../include/flashvm/stage_video.h#L49) |
<!-- source-links:end -->
