# fvm_stage_video_configure

[Русский](FVM_STAGE_VIDEO_CONFIGURE.ru.md) · [Guide](STAGE_VIDEO_PLANES.md) · [Tutorial](../examples/embedding/stage_video/README.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_configure(FVM_Context *context, unsigned int count);
```

Select how many video planes this presentation host manages. count ranges from 0 to [FVM_STAGE_VIDEO_MAX_PLANES](../include/flashvm/stage_video.h#L14) (4); the default is 0. No native device is implied. Reducing the count detaches removed higher-index planes, frees their last source snapshots and releases their GC roots. Increasing preserves existing planes and creates detached, hidden slots. [AS3 handles](AVM2_STAGE_VIDEO.md) of removed planes are retired immediately and never refer to a replacement at that index. An unchanged count is a no-op. A changed count requests a redraw. The next owner presentation can deliver [StageVideoAvailabilityEvent](AVM2_STAGE_VIDEO_EVENTS.md) for FP10.2 or newer.

context is a live VM context. Owner thread only, outside collection, resource release or destruction. Synchronous, without waiting for a device or calling script. Include flashvm/stage_video.h and link FlashVM.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44): count accepted. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context or count; state unchanged.

```c
fvm_stage_video_configure(context, 2);
```

Check the returned [FVM_Result](../include/flashvm/flashvm.h#L42); the tutorial provides an entire executable program. Implementation: [stage_video_c.cpp](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../include/flashvm/stage_video.h#L68) |
| `FVM_STAGE_VIDEO_MAX_PLANES` | macro / define | [include/flashvm/stage_video.h:14](../include/flashvm/stage_video.h#L14) |
<!-- source-links:end -->
