# SWF 10 dynamic Sound

[Русский](AVM2_SWF10_DYNAMIC_SOUND.ru.md) · [Sound.play reference](AVM2_SOUND_PLAY.md) · [SampleDataEvent](AVM2_SWF10_SAMPLE_DATA_EVENT.md) · [Tutorial](../examples/actionscript/swf10_dynamic_sound/README.md)

An empty Sound with a sampleData listener can act as a producer supplied by an application, not a loaded file. This is useful for generated signals, voice processing, multimedia filters and the FlashVM user interface of an independent DisVM/Limbo service. There is no browser, network grant or required MP3. Actual audio output is still selected and authorized by the host.

## Architecture and ownership

1. Sound.play creates a native-backed SoundChannel, retains its listener source and queues one producer. Before the first PCM is requested the call returns the channel, so a client can attach SOUND_COMPLETE or stop it immediately.
2. At an owner safe point ([fvm_script_sound_poll](../src/standard/linked_sound_completion.cpp#L243), reached by [fvm_timers_poll](../include/flashvm/timers.h#L22)), the producer dispatches the existing typed SampleDataEvent to Sound. It has a fresh managed ByteArray and an absolute generated frame offset, at 44.1 kHz. The event's final data reference is used; its byte cursor is ignored. The source and eventual buffer stay rooted across user calls and GC.
3. [fvm_sound_sample_data_pcm](FVM_SOUND_SAMPLE_DATA_PCM.md) decodes complete stereo float32 pairs to S16. A block shorter than 2048 frames seals the producer; 2048..8192 promises another block. Misaligned or oversized blocks fail without partially submitting new PCM. START/APPEND copy the native bytes using the already existing progressive mixer; consumed PCM is compacted. No VM pointer or script callback is stored by an audio worker.
4. The owner queries the source position and requests at most one block per live producer in each poll when approximately 2048 or fewer generated frames remain. The native mixer owns resampling, gain and stop. A closed voice drains and reports natural completion; an empty first block completes without opening a native voice. SoundChannel.stop and SoundMixer.stopAll cancel upcoming callbacks (even before START); they do not manufacture a natural completion.

The interpreter and native JIT both use the same service dispatch and native conversion. SoundChannel has the existing SoundTransform, position and peak API; callbacks are invoked on the context owner and can run either engine, never on a mixer or device callback. New producers created from a callback are not dispatched in the same poll.

## Compatibility and bounds

The historic API is described in the [HARMAN SampleDataEvent reference](https://airsdk.dev/reference/actionscript/3.0/flash/events/SampleDataEvent.html) and the [Adobe AS3 developer guide](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf). FlashVM's owner-poll timing, exact S16 quantization, treatment of malformed blocks and initial empty completion are explicit implementation decisions; the historical Player has not been used as an independent timing/edge oracle. Dynamic play is admitted only from SWF 10 and with a progressive host callback. Legacy providers, empty sounds without listeners and SWF 9 obtain null rather than starting an unsupported voice. The existing external MP3 path remains separate. startTime and loops are ignored by this finite streaming producer; stricter historical invalid-call cases for dynamic Sound properties and load are not yet matched. A later source load cancels the queued producer at its next request. Multiple channels are independent in the native queue, but the precise historical behavior for concurrent dynamic plays of the same Sound is not yet established.

Low latency requires frequent owner polls (in a standalone host, regardless of the graphical frame rate) and a bounded native queue. More frames per callback increase the time before a refill is required. Actual device latency, underrun behavior across platforms, microphone SampleDataEvent capture, embedded Sound and Speex are separate acceptance tasks. Do not treat headless native mixer testing as evidence of a physical device.

## Verification

- [Lifecycle SWF](../tests/fixtures/avm2/swf10/SoundDynamicMovie.as): first block after play returns, two starts and one final append, final payload replacement, natural and empty completion, stop before START, stop during a refill, global stop before START.
- [Real mixer host](../tests/avm2_sound_dynamic.cpp): verifies source PCM and mixed output exactly, forces GC between calls, checks native-entry counters and zero fallback.
- [SWF 9 / old host gate](../tests/fixtures/avm2/swf9_spatial_gate/SoundDynamicGateMovie.as), [native converter test](../tests/sound_sample_data.c), [malformed refill](../tests/fixtures/avm2/swf10/SoundDynamicBadBlockMovie.as).
- [Native scheduler](../src/standard/linked_sound_completion.cpp), [AVM2 producer](../src/avm2/library_sound_dynamic.cpp), [portable binary32 to S16](../src/swf/sound_sample_data.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_script_sound_poll` | function | [src/standard/linked_sound_completion.cpp:243](../src/standard/linked_sound_completion.cpp#L243) |
| `fvm_sound_sample_data_pcm` | function | [include/flashvm/sound_sample_data.h:39](../include/flashvm/sound_sample_data.h#L39) |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
<!-- source-links:end -->
