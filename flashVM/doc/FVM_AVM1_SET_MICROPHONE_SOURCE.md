# fvm_avm1_set_microphone_source

[Русский](FVM_AVM1_SET_MICROPHONE_SOURCE.ru.md) · [Microphone](AVM1_MICROPHONE.md)

Include `flashvm/avm1_microphone.h` and link FlashVM.

```c
FVM_Result fvm_avm1_set_microphone_source(FVM_Context *context, const char *name);
```

Call on the owner of `context` between script invocations, after installing
the standard library. Pass a NUL-terminated UTF-8 device label from one to
[`FVM_AVM1_MICROPHONE_NAME_MAX_BYTES`](../include/flashvm/avm1_microphone.h#L13) bytes. FlashVM copies the label and
pins the new Microphone. `Microphone.get()` returns this object and
`Microphone.names` includes the label. Pass null to revoke the source.

Replacing or revoking the source removes its stream attachments, cancels
queued audio on those streams and releases its pin. The previous microphone
can deliver `Microphone.Muted` and `onActivity(false)` synchronously. The
host owns native device selection, opening and cleanup.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) completes registration or revocation. A null or unsafe context
or invalid UTF-8 label returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Registering before
standard installation returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Allocation or script errors
propagate. A callback error after replacement leaves the new grant in place.

The [desktop adapter](../src/multimedia/audio/sdl_microphone.c) registers
the name before running the authorized root. It opens capture on demand
from [`fvm_avm1_microphone_rate`](FVM_AVM1_MICROPHONE_RATE.md) and supplies
samples through [`fvm_avm1_microphone_frame`](FVM_AVM1_MICROPHONE_FRAME.md).
[Implementation](../src/standard/microphone_pcm.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:45](../include/flashvm/avm1_microphone.h#L45) |
| `FVM_AVM1_MICROPHONE_NAME_MAX_BYTES` | macro / define | [include/flashvm/avm1_microphone.h:13](../include/flashvm/avm1_microphone.h#L13) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:32](../include/flashvm/avm1_microphone.h#L32) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:25](../include/flashvm/avm1_microphone.h#L25) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
