# fvm_stage_video_place

[Русский](FVM_STAGE_VIDEO_PLACE.ru.md) · [Guide](STAGE_VIDEO_PLANES.md) · [Tutorial](../examples/embedding/stage_video/README.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_place(FVM_Context *context, unsigned int index, const FVM_StageVideoPlacement *placement);
```

Copy placement for index [0,count). x and y may be negative; width and height must be finite and nonnegative. All four coordinates are logical stage pixels, not twips. Zero extent requests hiding without detaching. depth is the signed painter order; equal depths resolve by index. The borrowed placement is not retained. A changed placement advances revision and requests redraw; equal values do not.

context is a live VM context. Owner thread only, outside collection, resource release or destruction. Synchronous, without waiting for a device or calling script. Include flashvm/stage_video.h and link FlashVM.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44): placement accepted. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context/index, null placement, NaN, infinity or negative extent; previous placement unchanged.

```c
FVM_StageVideoPlacement p = {10, 20, 320, 180, 0};
fvm_stage_video_place(context, 0, &p);
```

Check the returned [FVM_Result](../include/flashvm/flashvm.h#L42); the tutorial provides an entire executable program. Implementation: [stage_video_c.cpp](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:100](../include/flashvm/stage_video.h#L100) |
| `FVM_StageVideoPlacement` | struct | [include/flashvm/stage_video.h:20](../include/flashvm/stage_video.h#L20) |
<!-- source-links:end -->
