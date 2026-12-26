# Prepare a reusable ElementFormat style

[Русский](README.ru.md) · [Source](ElementFormatMovie.as) · [Expected output](ElementFormatMovie.trace.txt) · [ElementFormat API](../../../doc/AVM2_SWF10_ELEMENT_FORMAT.md)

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
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_element_format/ElementFormatMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_graphics_options_admission --ruffle ruffle-asc \
  --swf-version 9 --expect-unsupported flashVM/examples/actionscript/swf10_element_format/ElementFormatMovie.as
```

## 2. Read the trace

1. Compare defaults and explicit, showing the constructor's full style fields and independent font description.
2. Check that the attached description locks; invalid sizes, selectors and types leave fields unchanged.
3. Verify clone returns an independent unlocked style and its own copy of the description. An attempt to unlock the original must fail.
4. This style does not lay out text. Use [ElementFormatGCMovie](../../../tests/fixtures/avm2/swf10_element_format_gc/ElementFormatGCMovie.as) to check retention through collection.

Both ASC modes and both VM modes must match the trace. Static ElementFormat dependencies must be rejected in SWF 9. The dynamic probe checks that the class name is absent.
