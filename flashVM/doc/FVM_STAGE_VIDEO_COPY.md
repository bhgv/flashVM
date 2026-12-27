# fvm_stage_video_copy

[Русский](FVM_STAGE_VIDEO_COPY.ru.md) · [Guide](STAGE_VIDEO_PLANES.md) · [Tutorial](../examples/embedding/stage_video/README.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_copy(FVM_Context *context, unsigned int index, unsigned long revision, void *dst, size_t capacity);
```

Copy the current picture of index [0,count) only for the exact revision previously read. dst points to caller-owned writable storage of at least capacity bytes, never retained. Required capacity is frame_bytes. Rows are packed RGBA8 straight alpha, top-left origin, without padding. A larger capacity is fine; only frame_bytes are written. This is native trusted-host output, not ActionScript pixel extraction. The call does not run script or decode media.

context is a live VM context. Owner thread only, outside collection, resource release or destruction. Synchronous, without waiting for a device or calling script. Include flashvm/stage_video.h and link FlashVM.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44): frame copied. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): stale/zero revision, detached or no frame. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context/index, null destination or insufficient capacity. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) or [FVM_ERROR](../include/flashvm/flashvm.h#L45): current snapshot failed. Any error leaves destination unchanged.

```c
fvm_stage_video_copy(context, 0, info.revision, pixels, info.frame_bytes);
```

Check the returned [FVM_Result](../include/flashvm/flashvm.h#L42); the tutorial provides an entire executable program. Implementation: [stage_video_c.cpp](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:124](../include/flashvm/stage_video.h#L124) |
<!-- source-links:end -->
