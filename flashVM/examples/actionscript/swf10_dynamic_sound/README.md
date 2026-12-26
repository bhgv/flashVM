# Tutorial: produce two dynamic audio blocks

[Русский](README.ru.md) · [Source](SoundDynamicTutorial.as) · [Sound.play](../../../doc/AVM2_SOUND_PLAY.md) · [Dynamic architecture](../../../doc/AVM2_SWF10_DYNAMIC_SOUND.md)

The application is a producer: no file, decoder or network. A short original low-amplitude calibration signal is delivered to the common native mixer. In the test host no physical output is opened; every input pair and mixed frame is compared with an independent integer oracle.

## Build and run

From the repository root, use CMake, C/C++ toolchains, enabled JIT and Java. Use the existing pinned Ruffle ASC checkout at revision 02ba23c03a2c777d05ccc74af0cd5d733a23aebd for declarations and compiler, not its runtime.

```sh
cmake -S flashVM -B build-audio -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_BUILD_TESTS=ON
cmake --build build-audio --target flashvm_tests_avm2_sound_dynamic
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-audio/flashvm_tests_avm2_sound_dynamic flashVM/examples/actionscript/swf10_dynamic_sound/SoundDynamicTutorial.as
```

The test compiles both ASC variants as SWF 10 and runs both actual execution modes. Expected trace:

```text
queued
block 0 4096
block 4096 32
complete true
```

1. Create a Sound without URLRequest, subscribe to SampleDataEvent.SAMPLE_DATA and request play. If the host has no progressive PCM service, the channel is null.
2. Attach SOUND_COMPLETE to the returned channel. The first request occurs at the next owner poll. Event.position is a frame offset, not a byte offset or a millisecond count.
3. Write exactly two float32 values per frame using event.data.writeFloat; amplitude is ±0.125 and both channels are equal. First supply 4096 frames. The common host/mixer owns its own copy and plays it.
4. At position 4096 write a final 32-frame calibration tail. Fewer than 2048 frames closes generation. Wait for the channel's natural completion and remove subscriptions. To cancel instead, use channel.stop; no natural completion follows.

| API | Meaning |
|---|---|
| [Sound.play](../../../doc/AVM2_SOUND_PLAY.md) | Create a channel, defer the first event; null if unavailable. |
| [SampleDataEvent](../../../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.md) | Fresh owned ByteArray and frame offset. |
| ByteArray.writeFloat / endian | Encode a single channel value in chosen byte order; two per frame. |
| SoundChannel.stop / Event.SOUND_COMPLETE | Cancel or observe natural drain. |
| [Common C block converter](../../../doc/FVM_SOUND_SAMPLE_DATA_PCM.md) | Bounded float32-to-S16; same native path for JIT and interpreter. |

A real standalone player must install the streaming sound host and poll the context frequently enough. This example does not validate sound-device latency; see the guide for current limits.
