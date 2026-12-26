# Prepare a text block and edit a paragraph

[Русский](README.ru.md) · [API](../../../doc/AVM2_SWF10_TEXT_BLOCK.md) · [Source](TextBlockMovie.as) · [Trace](TextBlockMovie.trace.txt)

This SWF 10 example needs no window, system font or FONTS. It does not render TextLine; it demonstrates content indices and independent composition settings.

## Build and run

From the repository root with Git, C/C++, CMake, Ninja, Python 3 and Java. Skip the first three commands if the pinned ASC checkout is ready. To check with FONTS use text-jit.defs and another build directory.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-block -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-block --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_group_tree
ctest --test-dir build-block --output-on-failure --no-tests=error -R '^flashvm_tests_avm2_group_tree$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-block/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 \
  flashVM/examples/actionscript/swf10_text_block/TextBlockMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-block/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 --ticks 2 \
  flashVM/tests/fixtures/avm2/swf10_block_gc/BlockGCMovie.as
```

## Follow the program

1. Create a text leaf with a surrogate pair, a graphic marker and final text. GroupElement and an inner group establish the tree without rendering.
2. Construct two TabStop records (start and decimal) and a SpaceJustifier. Pass them with FontDescription to TextBlock; composition settings are separate from the individual leaves.
3. The owner/edit/ungroup traces verify raw UTF-16 positions and live links through parents. Replacing three units with two moves the following indices by one.
4. Mutate the input vector and justifier, then the returned configuration. The stored configuration does not change.
5. Clone a justifier and use the locale factory: ja-JP selects EastAsianJustifier, en_US selects SpaceJustifier. Modify the original Japanese settings after assignment.
6. Attempt to adopt an occupied root or child, supply unsorted or null tabs, assign negative values or auto rotation. Catch the errors and inspect the unchanged state.
7. Probe fixed members and empty line state, then transfer a root by detaching it first. The original block retains independent user data.

[BlockGCMovie](../../../tests/fixtures/avm2/swf10_block_gc/BlockGCMovie.as) retains only a leaf and checks its block after GC on the second tick. The [direct C regression](../../../tests/avm2_group_tree.cpp) exercises shared ownership/index entry points. Compare both ASC variants and both engine traces, including actual native JIT entry counts.

## API

[TextBlock / TabStop / TextJustifier / SpaceJustifier / EastAsianJustifier](../../../doc/AVM2_SWF10_TEXT_BLOCK.md) · [GroupElement](../../../doc/AVM2_SWF10_GROUP_ELEMENT.md) · [ContentElement](../../../doc/AVM2_SWF10_CONTENT_ELEMENT.md). [TextLine](../../../doc/AVM2_SWF10_TEXT_LINE.md) and the [font tutorial](../swf10_font_metrics/README.md) demonstrate the first visual composition profile. This SWF also tests the empty block and missing face.
