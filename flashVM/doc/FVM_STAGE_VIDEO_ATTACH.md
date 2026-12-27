# fvm_stage_video_attach

[Русский](FVM_STAGE_VIDEO_ATTACH.ru.md) · [Guide](STAGE_VIDEO_PLANES.md) · [Tutorial](../examples/embedding/stage_video/README.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_attach(FVM_Context *context, unsigned int index, FVM_Object *stream);
```

Bind index, in [0,count), to a live same-context NetStream object or null to detach. No other object type or foreign context is accepted. A source is strongly retained while any plane uses it, and its pixels are copied once per distinct source rather than once per plane. A new source starts with the latest cached picture if available. Reattaching the same live stream or detaching an already detached plane changes nothing. Changing attachment preserves placement and requests redraw. Stream ownership is shared with the VM, not transferred to the host.

context is a live VM context. Owner thread only, outside collection, resource release or destruction. Synchronous, without waiting for a device or calling script. Include flashvm/stage_video.h and link FlashVM.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44): binding accepted (inspect frame_status separately for allocation/decoder errors). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context, index or stream; state unchanged. [FVM_ERROR](../include/flashvm/flashvm.h#L45): internal source-slot invariant violated, not expected for valid calls.

```c
fvm_stage_video_attach(context, 0, stream);
fvm_stage_video_attach(context, 0, 0);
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
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:64](../include/flashvm/stage_video.h#L64) |
<!-- source-links:end -->
