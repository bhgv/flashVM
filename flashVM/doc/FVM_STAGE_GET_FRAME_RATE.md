# fvm_stage_get_frame_rate

[Русский](FVM_STAGE_GET_FRAME_RATE.ru.md) · [Stage and events](AVM2_SCENES_EVENTS.md)

Use the live Stage rate to set the deadline for the next presentation tick.
An AS3 movie can change this rate in a frame, input, timer or render callback.

```c
#include <flashvm/stage.h>

FVM_Result fvm_stage_get_frame_rate(FVM_Context *context, double *out);
```

Pass the borrowed context for a loaded canonical SWF and writable storage for
one `double`. On success, `*out` receives frames per second. The initial
rate comes from the SWF header. A zero header rate uses 12 frames per second.
AS3 can set `Stage.frameRate` between 0.01 and 1000 frames per second.
A successful movie replacement restores the new movie's initial rate.

Link with FlashVM. Call on the context owner and keep the context and output
storage alive throughout the call. It reads a scalar without running
ActionScript or blocking on a device.

| Result | Meaning |
| --- | --- |
| [`FVM_OK`](../include/flashvm/flashvm.h#L44) | The current rate was written. |
| [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) | The context contains no canonical SWF. |
| [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) | An argument is null, or the context is collecting, releasing or destroying. |

On failure, the output value retains its previous value. At a host frame
boundary, the next period in milliseconds is `1000.0 / rate`. Read the rate
again after callbacks. To pass elapsed time directly, use [fvm_advance](FVM_ADVANCE.md).
The original header remains available from [`fvm_swf_info`](../include/flashvm/swf.h#L53).

[Declaration](../include/flashvm/stage.h) ·
[Implementation](../src/swf/context_playback.cpp) ·
[Clock test](../tests/avm2_stage_render.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_Context` | struct | [src/core/runtime.hpp:369](../src/core/runtime.hpp#L369) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_get_frame_rate` | function | [include/flashvm/stage.h:51](../include/flashvm/stage.h#L51) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../include/flashvm/swf.h#L53) |
<!-- source-links:end -->
