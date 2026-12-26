# Share one font request between two labels

[Русский](README.ru.md) · [Source](FontRequestMovie.as) · [Expected output](FontRequestMovie.trace.txt) · [FontDescription API](../../../doc/AVM2_SWF10_FONT_DESCRIPTION.md)

## 1. Run the example

Start at the repository root with C and C++ compilers, CMake, Ninja, Git, Java and Python 3. Skip the first three commands if the pinned ASC checkout is ready. This is a headless trace example.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_options_admission
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_timeline \
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_font_description/FontRequestMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_graphics_options_admission --ruffle ruffle-asc \
  --swf-version 9 --expect-unsupported flashVM/examples/actionscript/swf10_font_description/FontRequestMovie.as
```

## 2. Read the trace

1. Compare `defaults` with `explicit`. Both requests start unlocked. The second explicitly supplies all six arguments.
2. Lock the original and try to change the weight. The lines `locked normal` and `still true` show that the write and the attempted unlock failed.
3. Edit the clone. `copy` keeps the Cyrillic family name, while `source` keeps the original style. Check the invalid values at the end of the trace. Each error leaves the previous value in place.
4. The example contains no font, so expect `absent false`. Run the [embedded example](../swf10_font4/README.md) to see a positive match after GC. The two examples share the same implementation.

Both ASC modes must agree with the trace for SWF 10. SWF 9 must reject the static dependency before the constructor runs. For a runtime-only probe see [TextOptionsGateMovie](../../../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as).
