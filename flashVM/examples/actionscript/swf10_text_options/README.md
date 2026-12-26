# Inspect Flash Text Engine options from a movie

[Русский](README.ru.md) · [Source](TextOptionsTutorial.as) · [All 65 constants](../../../doc/AVM2_SWF10_TEXT_OPTIONS.md)

## Run from the repository root

Use CMake, Ninja, a C/C++ toolchain, Python 3 and Java. Prepare the pinned Ruffle ASC checkout using the first three commands of the [embedded font lesson](../swf10_font4/README.md). No system fonts, display or network service are needed to play this example.

```sh
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline \
  flashvm_tests_avm2_graphics_options_admission
asc=flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py
example=flashVM/examples/actionscript/swf10_text_options/TextOptionsTutorial.as
gate=flashVM/tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as
python3 "$asc" --ruffle ruffle-asc --runner build-text/flashvm_tests_avm2_timeline "$example"
python3 "$asc" --ruffle ruffle-asc --runner build-text/flashvm_tests_avm2_timeline \
  --swf-version 9 "$gate"
python3 "$asc" --ruffle ruffle-asc --runner build-text/flashvm_tests_avm2_graphics_options_admission \
  --swf-version 9 --expect-unsupported "$example"
```

## Follow the checks

1. Ask `ApplicationDomain.currentDomain` about `flash.text.engine.FontLookup`. The same short name under `flash.text` is absent. Resolve the real class with `getDefinitionByName` and compare it with the imported class.
2. Keep the receiver typed as Object, so the VM must read the constants. `FontLookup.EMBEDDED_CFF` matches `FontType.EMBEDDED_CFF`. The property belongs to the class and is non-enumerable. A computed write raises 1074 and the next read still returns `embeddedCFF`.
3. Compare the [trace](TextOptionsTutorial.trace.txt) for all 18 classes. For an experiment, replace the last `option.UPPERCASE` with `option.LOWERCASE`. Only the last value should change, and the runner will report a mismatch. Restore the original before rerunning.
4. The [SWF 9 probe](../../../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) expects `gate false false` and `absent 1065`. The final command embeds the original static references in SWF 9. Both engines reject that input before any trace. No JIT execution is counted for rejected bytecode.

Each accepted movie runs through the interpreter and native JIT in both ASC modes. For the separate DisVM compilation and playback path see [the native project lesson](../../../doc/DIS_AS3_PLAYBACK.md).
