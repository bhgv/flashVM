# fvm_avm1_microphone_echo_requested

[Русский](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.ru.md) · [Microphone](AVM1_MICROPHONE.md#echo-suppression) · [C90 example](../examples/embedding/microphone_reference/README.md)

```c
#include "flashvm/avm1_microphone.h"
FVM_Result fvm_avm1_microphone_echo_requested(FVM_Context *context, int *out);
```

Read the currently registered microphone's script preference for echo suppression, between script/GC invocations on the owner thread. Returns 1 for requested and 0 otherwise. It is not a report of AEC hardware, device or platform support. Registration is explicit through [fvm_avm1_set_microphone_source](../include/flashvm/avm1_microphone.h#L27); no new permission or device is acquired.

**Results:** [FVM_OK](../include/flashvm/flashvm.h#L44) writes out; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means no registered microphone; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) means unsafe/invalid context or null out. Failed calls leave out unchanged. The value is independent of mute and capture-rate requests. Read before acquiring a playback reference for [fvm_avm1_microphone_frame_with_reference](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md); scripts can change this preference between calls.

[Implementation](../src/standard/microphone_pcm.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_echo_requested` | function | [include/flashvm/avm1_microphone.h:56](../include/flashvm/avm1_microphone.h#L56) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:72](../include/flashvm/avm1_microphone.h#L72) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
