# fvm_avm1_microphone_rate

[Русский](FVM_AVM1_MICROPHONE_RATE.ru.md) · [Microphone](AVM1_MICROPHONE.md)

Include `flashvm/avm1_microphone.h` and link FlashVM.

```c
FVM_Result fvm_avm1_microphone_rate(FVM_Context *context, unsigned int *rate);
```

Query capture demand between script invocations on the owner thread.
`context` and the writable `rate` output are borrowed. [`FVM_OK`](../include/flashvm/flashvm.h#L44) stores
zero if capture is inactive, or a requested mono PCM rate in Hz. Supported
results are 5512, 11025, 22050 and 44100. Zero means the host can stop the
capture device. A nonzero rate means a confirmed RTMP publication or
AS3 monitoring with streaming audio output needs the registered Microphone.

A null argument or a context executing script, collecting garbage or being
destroyed returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) and leaves the output unchanged.
The query performs no device I/O and invokes no script handlers.

Call after polling connection events and after any device reconfiguration.
The [SDL adapter](../src/multimedia/audio/sdl_microphone.c) opens capture at
the reported rate, reads bounded blocks, and submits them to
[`fvm_avm1_microphone_frame`](FVM_AVM1_MICROPHONE_FRAME.md).
[Implementation](../src/standard/microphone_pcm.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:45](../include/flashvm/avm1_microphone.h#L45) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:32](../include/flashvm/avm1_microphone.h#L32) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
