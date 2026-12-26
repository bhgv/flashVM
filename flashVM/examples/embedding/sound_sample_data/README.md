# Tutorial: decode a sampleData block in C89

[Русский](README.ru.md) · [Source](main.c) · [Function reference](../../../doc/FVM_SOUND_SAMPLE_DATA_PCM.md)

A standalone native host may use exactly the same binary32 conversion as both FlashVM execution modes, without a VM or device. The two original big-endian words 3E800000 and BE800000 encode +0.25 and -0.25. Query the frame count and whether another callback is needed, then decode into two caller-owned signed shorts. No allocations or callbacks.

From the detachable flashVM component:

```sh
cmake -S . -B build-pcm -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON -DFVM_BUILD_TESTS=ON
cmake --build build-pcm --target flashvm_examples_embedding_sound_sample_data_main
ctest --test-dir build-pcm -R '^flashvm_examples_embedding_sound_sample_data_main$' -V
```

Expected: frames=1 left=8192 right=-8192 more=0. Capacity is measured in shorts, not bytes. Return nonzero on any failure. The [function reference](../../../doc/FVM_SOUND_SAMPLE_DATA_PCM.md) specifies byte order, limits, ownership and result codes. Real playback requires a separate native transport selected by the application.
