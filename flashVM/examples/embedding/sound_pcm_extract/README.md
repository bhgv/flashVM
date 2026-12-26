# Tutorial: PCM conversion through the portable C ABI

[Русский](README.ru.md) · [Source](main.c) · [Function reference](../../../doc/FVM_SOUND_PCM_EXTRACT.md) · [Sound guide](../../../doc/AVM2_SWF10_SOUND_EXTRACT.md)

Use the same converter as AVM2 from a native standalone or DisVM integration host. No VM, device or decoder is necessary: two original signed test values represent two mono frames at 22,050 Hz. Call first with null output and zero capacity to learn the exact count; 100 requested frames clamp to four. Convert to the local byte buffer. Each stereo pair occupies eight bytes, and the first channel float for -32768 is BF 80 00 00 (-1.0) in big-endian.

## Build and run

From the detachable FlashVM component:

```sh
cmake -S . -B build-pcm -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON -DFVM_BUILD_TESTS=ON
cmake --build build-pcm --target flashvm_examples_embedding_sound_pcm_extract_main
ctest --test-dir build-pcm -R '^flashvm_examples_embedding_sound_pcm_extract_main$' -V
```

Expected output: pairs=4 first=bf800000.

[The only API call](../../../doc/FVM_SOUND_PCM_EXTRACT.md) is synchronous and allocation-free. Both source and destination are disjoint local arrays, valid through the call; no callbacks or ownership transfer. Check the result before displaying bytes. Return nonzero on failure or unexpected wire value. If your application uses long input, use bounded lengths and explicit seeks to avoid blocking; the caller owns I/O permissions and buffer lifetimes. No playback is tested.
