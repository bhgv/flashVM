# Justify interword spaces

[Русский](README.ru.md) · [Source](SpaceJustifierMovie.as) · [Contract](../../../doc/AVM2_FTE_SPACE_JUSTIFIER.md)

## Build and run

The C host registers the repository's original geometrical TTF as **FVM Justify**;
there is no system font dependency. Use C/C++, CMake, Ninja, Git, Java, Python 3
and fontTools. From the repository root, checkout the pinned independent ASC and
build the host and the regular C regression:

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_fte_justify flashvm_tests_text_layout_justify_all
ctest --test-dir build-text --no-tests=error --output-on-failure -R '^flashvm_tests_(avm2_fte_justify|text_layout_justify_all)$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_fte_justify \
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_space_justifier/SpaceJustifierMovie.as
```

Reuse an existing pinned checkout instead of cloning again. All font headers
and movies are generated in build/temporary directories, never committed.

## Follow the program

1. ElementFormat selects the exact host font, 40px; kerning off yields
   unambiguous 24px letters and 12px spaces.
2. TextElement provides "A V A V"; TextBlock owns it. Assign a SpaceJustifier
   with allButLast and false letterSpacing. Its copy is independent of the
   supplied object.
3. At width 90, the first line consumes four characters, including the
   trailing space. It has natural width 60, actual width 90, an interword
   space of width 42 and V at x=66. Its trailing atom has width zero.
4. Compose the next line from the preceding line. Its natural and actual
   widths are 60. With allIncludingLast, the last line also fills 90.
5. The ordinary and no-gap controls stay natural. Invalid tab and
   letter-spacing profiles throw an Error without attaching a line.
6. Add the first native TextLine to the display list. The [C host](../../../tests/avm2_fte_justify.cpp)
   checks independent detached geometry and the retained scene atom after GC.
   The runner compiles both ASC variants and compares the full [trace](SpaceJustifierMovie.trace.txt)
   in interpreter and native JIT, including its execution counters.

For a simple experiment, change the requested width and compare the actual
and natural width, but restore the source before running the exact trace test.
No full Adobe typography equivalence is asserted. Other formatting profiles
are enumerated in the [reference](../../../doc/AVM2_FTE_SPACE_JUSTIFIER.md).

### Additional checks

- CRLF: first A V\r\n consumes five UTF-16 units and expands to 90 before the following 60-wide line. A terminal LF stays 60 under allButLast; allIncludingLast gives 90.
- Mixed sizes and paints: A and space at 40 px, V at 20 px. Natural width 48, placed width 90, gap 54, V begins at 78. The native host checks the same snapshot after GC and the two paints; ordinary C JUSTIFY still leaves every paragraph end natural.
