# fvm_advance

**0.3107 · StatusEvent.** Each successful unpaused [fvm_advance](FVM_ADVANCE.md) with an active AIR root, even with zero elapsed time, delivers at most one queued status to an AS3-created ExtensionContext after normal playback work. The [dispatcher](../src/capi/fre_dispatch.cpp) rotates extensions and instances before entering a listener. Each instance retains FIFO order. No listener runs under the registry lock. The listener may call dispose, which drops all remaining messages on that instance. Listener errors propagate with the event consumed. Explicitly created host contexts still use [manual dispatch](FVM_FRE_CONTEXT_DISPATCH_STATUS.md). A direct movie clip step does not poll. [Regression](../tests/fre_air.cpp) covers pause, reentry, exceptions, self-disposal and three simultaneous queues.

[Русская версия](FVM_ADVANCE.ru.md) · [Declaration](../include/flashvm/flashvm.h#L97) · [Implementation](../src/swf/context_playback.cpp)

```c
#include <flashvm/flashvm.h>

FVM_Result fvm_advance(FVM_Context *context, double milliseconds);
```

Call with the context that owns a movie loaded by [`fvm_load_memory`](../include/flashvm/flashvm.h#L90). Pass the
finite, nonnegative time elapsed since the previous call in milliseconds.
The call converts elapsed milliseconds to ticks using the
[current Stage rate](FVM_STAGE_GET_FRAME_RATE.md) at entry. A rate change
from a frame callback applies to the next call. Fractional frame credit
carries into that call. The first complete tick enters frame 1. Sound
notifications, frame actions and `onEnterFrame` follow the MovieClip
timeline rules.

The host provides elapsed time and calls on the context's owning thread.
Render the same root after advancing. Timers, input capture and rasterization
have their own host entry points. [Root handle](SWF_ROOT.md) · [MovieClip timeline](SWF_MOVIECLIP_TIMELINE.md) · [Timers](TIMERS.md)

| Result | Meaning |
| --- | --- |
| [`FVM_OK`](../include/flashvm/flashvm.h#L44) | All due ticks ran, or the interval only accumulated fractional time. |
| [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) | Null context, invalid elapsed time, more than 65536 due ticks, or entry during advancing, sound delivery, GC or teardown. |
| [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) | There are no loaded movie bytes, or the root needs an unsupported SWF feature. |
| Other failures | Root import or execution failed. Import failure preserves the accumulated time. Once execution begins, effects already performed remain committed. Unissued ticks from a failed batch are discarded. |

A successful [`fvm_load_memory`](../include/flashvm/flashvm.h#L90) starts a new root and resets its clock. A failed
load preserves both. A callback on this clock cannot nest an advance or reload
the same context while the current batch runs. The API works with both
interpreter and JIT execution modes. [Loading](SWF_LOADING.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
