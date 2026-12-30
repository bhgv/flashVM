# fvm_avm1_microphone_frame

[Русский](FVM_AVM1_MICROPHONE_FRAME.ru.md) · [Microphone](AVM1_MICROPHONE.md)

Include `flashvm/avm1_microphone.h` and link FlashVM.

```c
FVM_Result fvm_avm1_microphone_frame(FVM_Context *context, const FVM_MediaFrame *frame);
```

Call between script invocations on the owner. Pass a borrowed
[`FVM_MediaFrame`](../include/flashvm/multimedia.h#L40) of kind [`FVM_MEDIA_AUDIO`](../include/flashvm/multimedia.h#L20) with one channel, native-endian
signed 16-bit samples and the rate reported by
[`fvm_avm1_microphone_rate`](FVM_AVM1_MICROPHONE_RATE.md). Set `samples`
between 1 and [`FVM_AVM1_MICROPHONE_MAX_SAMPLES`](../include/flashvm/avm1_microphone.h#L14). `size` is exactly two
bytes per sample. When `has_timestamp` is set, `seconds` is the first
sample's nonnegative timestamp on the host's monotonic clock. With an
unspecified timestamp the VM estimates the block start from receipt time
and sample count. Keep the buffer alive until this call returns.

Hosts with a recent played-audio reference can use [fvm_avm1_microphone_frame_with_reference](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md) instead.

Pass null to mark the registered source muted after stopping capture.
Microphone state changes can invoke `onStatus` or `onActivity` during the
call. A publication receives PCM only from its attached current source.
The transport keeps its own copy of any enqueued FLV audio packet.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) covers successful handling and a valid block with no active recipient.
[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) indicates an unregistered microphone. An unsafe context,
mismatching rate, invalid PCM view or invalid timestamp gives
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Allocation and script errors propagate. The host
owns capture and must never call this function from a device callback.

The [SDL adapter](../src/multimedia/audio/sdl_microphone.c) copies samples
into a ring on its device callback and delivers from the owner.
[Microphone implementation](../src/standard/microphone_pcm.inc) ·
[RTMP audio packet](../src/standard/connection/rtmp_publish_audio.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_microphone_frame_with_reference` | function | [include/flashvm/avm1_microphone.h:89](../include/flashvm/avm1_microphone.h#L89) |
| `FVM_AVM1_MICROPHONE_MAX_SAMPLES` | macro / define | [include/flashvm/avm1_microphone.h:14](../include/flashvm/avm1_microphone.h#L14) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:51](../include/flashvm/avm1_microphone.h#L51) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MEDIA_AUDIO` | macro / define | [include/flashvm/multimedia.h:20](../include/flashvm/multimedia.h#L20) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
