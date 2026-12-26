# Tutorial: extract and analyze a Sound as PCM

[Русский](README.ru.md) · [Source](SoundExtractTutorial.as) · [Sound.extract](../../../doc/AVM2_SOUND_EXTRACT.md) · [Guide](../../../doc/AVM2_SWF10_SOUND_EXTRACT.md)

A stand-alone application may analyze a loaded sound without opening an output device. This document class requests tone.mp3, waits for decoded completion, reads a bounded block, measures its absolute peak and resumes the Sound cursor. The local test host supplies an original analytical 11.025 kHz mono MP3; no media download is needed.

## Build and run

From the repository root, with CMake, C/C++ toolchains, JIT enabled and a Java runtime. Use the existing pinned Ruffle checkout at revision 02ba23c03a2c777d05ccc74af0cd5d733a23aebd for ASC declarations (not runtime). The ASC helper verifies its compiler hash.

```sh
cmake -S flashVM -B build-audio -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_BUILD_TESTS=ON
cmake --build build-audio --target flashvm_tests_avm2_sound_extract
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-audio/flashvm_tests_avm2_sound_extract flashVM/examples/actionscript/swf10_sound_extract/SoundExtractTutorial.as
```

The runner compiles both ASC variants, wraps each as SWF 10, installs the data host and compares interpreter and native JIT traces. Expected:

```text
block 256 2048 true true
next 16 128
```

## Walkthrough

1. Instantiate Sound as an owned field so it survives asynchronous loading. Subscribe to COMPLETE then load a local URLRequest. The host resolves the final location and delivers the original fixture through the ordinary data request service.
2. On completion create a ByteArray. Read 256 stereo pairs at output-frame position 4416. The array now holds 2048 bytes. Reset its byte position, not the Sound cursor.
3. Read two float32 values per frame using readFloat; compute the maximum absolute value. A non-empty analytical signal is present and peak is at most 1.
4. Allocate the next ByteArray and call extract with no explicit start; this reads up to 16 further pairs. Remove the subscription. VM-owned source and arrays are collected normally. No playback is started.

| API | Effect and ownership |
|---|---|
| Sound.load(new URLRequest(...)) | Schedules host GET; async completion, source owned by Sound. |
| EventDispatcher.addEventListener / removeEventListener | Retain and release owner-thread callback subscription. |
| [Sound.extract](../../../doc/AVM2_SOUND_EXTRACT.md) | Synchronous shared native conversion; preserves existing buffer suffix, returns pairs, no ownership transfer. |
| ByteArray.position / readFloat / length | Byte cursor, endian float read, byte count; array owned by VM. |

For a different host provide an admitted local MP3 named tone.mp3, confirm the final location and handle I/O errors; the exact trace assumes the analytical project vector. Invalid arguments, denied provenance or insufficient memory are reported by the runtime. No dynamic SampleDataEvent generation or actual audio-device acceptance is claimed.
