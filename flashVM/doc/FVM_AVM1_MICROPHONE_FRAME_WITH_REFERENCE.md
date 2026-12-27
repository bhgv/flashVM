# fvm_avm1_microphone_frame_with_reference

[Русский](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md) · [Capture without reference](FVM_AVM1_MICROPHONE_FRAME.md) · [C90 example](../examples/embedding/microphone_reference/README.md)

```c
#include "flashvm/avm1_microphone.h"
FVM_Result fvm_avm1_microphone_frame_with_reference(FVM_Context *context,
    const FVM_MediaFrame *frame, const short *reference, size_t count);
```

Submit a captured PCM block on the owner thread following the same contract as [fvm_avm1_microphone_frame](../include/flashvm/avm1_microphone.h#L47). Additionally supply mono native-endian signed 16-bit samples of already-played audio at [FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ](../include/flashvm/avm1_microphone.h#L19) (4000 Hz), oldest first. Count ranges from 0 to [FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES](../include/flashvm/avm1_microphone.h#L20) (1024, 256 ms). The host prepares this reference from its actual output clock; never use queued but not yet heard audio. Count 0 supplies no reference. Null frame (mute) requires count 0. Keep both buffers alive through return; VM does not retain either.

When the registered microphone [requests suppression](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.md), the existing bounded correlation-based gain stage uses this reference before measurement/publication/monitoring. A matching signal can be reduced to one quarter amplitude; unmatched, absent or insufficient reference ramps toward unity. Disabling suppression restores normal gain. This is not a full-duplex adaptive AEC and does not open or configure audio devices. The host can continue using its own capture and mixer.

**Results:** same as [fvm_avm1_microphone_frame](../include/flashvm/avm1_microphone.h#L47), with [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for excessive count, positive count with null reference or a mute call carrying reference. Invalid reference is rejected before capture mutation or callbacks. No source returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). [FVM_OK](../include/flashvm/flashvm.h#L44) also includes a valid block without active recipients.

[Native PCM test](../tests/microphone_echo_public.cpp) · [Shared suppressor](../src/standard/microphone_echo.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES` | macro / define | [include/flashvm/avm1_microphone.h:20](../include/flashvm/avm1_microphone.h#L20) |
| `FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ` | macro / define | [include/flashvm/avm1_microphone.h:19](../include/flashvm/avm1_microphone.h#L19) |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:47](../include/flashvm/avm1_microphone.h#L47) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:72](../include/flashvm/avm1_microphone.h#L72) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
