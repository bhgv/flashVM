# Measure a font and compose a native line

[Русский](README.ru.md) · [API](../../../doc/AVM2_SWF10_FONT_METRICS.md) · [getFontMetrics](../../../doc/AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.md) · [C host runner](../../../tests/avm2_font_metrics_device.cpp)

This example has three standalone SWF 10 document classes and a companion linked CFF movie. Use FontMetricsMovie for the typed object contract in any build, DeviceMetricsMovie for measuring a face installed by C, BidiMovie for bidirectional text, and the [Font4Movie](../swf10_font4/README.md) for a movie-owned CFF. None need a system font or a window.

## Build and run

From the repository root, use Git, C/C++ toolchain, CMake, Ninja, Python 3 and Java. Skip the first three commands if the pinned ASC checkout is already present. The original CFF fixture is generated at build time from Python source; no platform font is required.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
root="$PWD"
mkdir -p build-text
(
  cd build-text
  cmake "$root/flashVM" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DFVM_DEFS_FILE="$root/flashVM/cmake/profiles/text-jit.defs" \
    -DFVM_RUFFLE_ASC_ROOT="$root/ruffle-asc" \
    -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
  for target in avm2_timeline font_fte_metrics avm2_font_metrics_device text_layout_line_at; do
    cmake --build . --target "flashvm_tests_$target" -- -j4
  done
  ctest --output-on-failure -R '^flashvm_tests_(font_fte_metrics|avm2_font_metrics_device|text_layout_line_at)$|^flashvm_fte_bidi_source$'
)
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 \
  flashVM/examples/actionscript/swf10_font_metrics/FontMetricsMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_font_metrics_device --ruffle ruffle-asc --swf-version 10 \
  flashVM/examples/actionscript/swf10_font_metrics/DeviceMetricsMovie.as
python3 flashVM/tests/fixtures/avm2/font4/run.py --ruffle ruffle-asc \
  --runner build-text/flashvm_tests_avm2_timeline
```

All ASC runs use optimized and unoptimized ABC, interpreted and real native JIT. The CFF packer also checks FWS and CWS and keeps a snapshot through GC on the second tick. For the no-font profile replace text-jit.defs by minimal-jit.defs and build in a separate directory; run the two CTest cases and FontMetricsMovie but omit DeviceMetricsMovie's SWF playback and Font4Movie. The direct host registration check then expects UNSUPPORTED.

## Read the source and verify the result

- [FontMetricsMovie.as](FontMetricsMovie.as): construct an explicit Rectangle and nine typed fields. Verify identity and print reference values. Replace the rectangle and one thickness, preserving the original rectangle. Use Object to test sealed members and incompatible assignments. The nonexistent face must raise Error; invoking the method with an extra argument raises ArgumentError. See [trace](FontMetricsMovie.trace.txt).
- [DeviceMetricsMovie.as](DeviceMetricsMovie.as): use FontDescription with family FVM Device and weight bold, then ElementFormat with size 20. The C host registers regular and bold slots before VM playback, both from an original CFF fixture. A snapshot measures y=-16, width=20, missing subscript scale is NaN. Change size to 10, observe y=-8 and width=10, while old width stays 20. Request italic; the explicit style is absent. See [trace](DeviceMetricsMovie.trace.txt).
- [Font4Movie.as](../swf10_font4/Font4Movie.as): the packer supplies DefineFont4 and SymbolClass. Request the embedded bold-italic family, compare independently allocated emBox rectangles, change size, observe earlier snapshots unchanged and check one after collection. This exercises the very same native class and C API but a different face owner.
- [Direct C test](../../../tests/font_fte_metrics.c): use the real font; verify absent OS/2 values, then privately modify precise fixture fields and verify units, sign, ratios, scaling at 20/40/0 px and failure atomicity. The byte copy and native handle are destroyed separately.

Try changing the DeviceMetricsMovie font name or its weight to an unregistered style. Catch Error instead of silently substituting another font. Restore the authored input when comparing the exact trace.

The FontMetrics examples measure the em box, not text width. DeviceMetricsMovie creates a locked TextElement and a TextBlock. Call createTextLine with width 100, then pass the first line to continue: UTF-16 lengths are 5 and 3. Inspect the chain, character lookup, insufficient width and fitSomething. Release the second line, edit the text, observe invalidation, and recompose. Place the first with addChild, x=10 and y=30 (baseline). After GC the C host checks the chain and actual scene glyph pixels, then separately checks [detached composition](../../../doc/AVM2_FTE_LINE_LAYOUT.md). [TextLine API](../../../doc/AVM2_SWF10_TEXT_LINE.md) describes the admitted settings and errors. Keep the fixture text unchanged when comparing the exact trace.

### Atoms and frozen lines

Continue with the tutorial SWF: call getAtomBounds(1) for the second atom's logical baseline-relative rectangle. Both UTF-16 indices of the supplementary scalar identify one atom, while CRLF outside the shaped span yields −1. The second line's tab starts at x=12 and occupies 24 pixels. Force AAAA to wrap; the first atom of the next line is not a new word boundary. Check the combined A with a combining mark. checkAtoms and checkSceneAtoms compare logical geometry, scale and spatial projection; a Sprite can also be added and removed as a highlight. checkValidity assigns a temporary label and restores valid. Content edits create irreversible runtime invalidation. checkStatic freezes the line: block links and the atom table disappear, but its contours remain on Stage. After GC the C host verifies these properties, frozen-line pixels, table ownership and retention of a custom label from C memory. [Atoms and validity reference](../../../doc/AVM2_FTE_ATOMS.md).

The checkBoundaries procedure then walks stored atom edges and Unicode word boundaries. Compose all four narrow AAAA lines before searching to the end of the word; incomplete or invalid coverage raises Error. The trace verifies strict UTF-16 navigation, preservation of surrogate/CRLF and combining clusters, RangeError, temporary invalidation and restoration. See [TextBlock navigation](../../../doc/AVM2_FTE_BOUNDARY.md).

The checkGroupedSource procedure creates nested groups with the same locked format and a combining sequence spanning two leaves. Verify the two atoms, full-text word boundary and the original ownership. A descendant edit invalidates the line; mixed shaping locales reject atomically, and restoring the original format permits a new line. See [homogeneous group layout](../../../doc/AVM2_FTE_GROUP_LAYOUT.md).

The checkMixedFaces procedure composes real 20/10 px faces with advances 12/6, checks proportional metrics across a wrap and refuses a font switch inside the combining cluster. See [FTE mixed faces](../../../doc/AVM2_FTE_MIXED_FACES.md).

The checkMixedPaint procedure uses two A leaves, red alpha 1 and green alpha 0.5, width 24 px; wrapping at 12 px preserves green on the second line. The C host checks distinct outlines and actual scene pixels after GC. See [paint paths](../../../doc/AVM2_FTE_MIXED_PAINT.md).

The checkStartTabs procedure verifies stops at 20, 50 and 86, width 98 px, copied vector isolation. CENTER at 25 then aligns the letter midpoint and DECIMAL at 50 the start of token A (positions 19 and 50); END at 25 instead gives position 13. Reassigning the vector invalidates the old line; createTextLine creates a new snapshot. See [tab stops](../../../doc/AVM2_FTE_START_TABS.md) and [C90](../../../doc/FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.md).

With lineOffset 6 verify local START positions 14 and 80 instead of 20 and 86, plus a default-grid line width of 42 px. C tests cover both signs of grid origin.

### Bidirectional lines

[BidiMovie.as](BidiMovie.as) builds a mixed LTR/RTL line and a pure
RTL line with base level 1. In the [trace](BidiMovie.trace.txt), four
logical indices correspond to visual x = 0, 24, 12, 36; odd levels 1
belong to RTL clusters. Two RTL atoms test word boundaries at visual left,
Stage hit testing and paragraph completion. In `checkWrapped`, a
24 px line consumes two characters; a 36 px next line starts with a
neutral hyphen retaining level 1 from the whole paragraph. CRLF consumes
two UTF-16 indices without an atom. The independent [layout test](../../../tests/text_layout_line_at.cpp)
checks original byte indices, glyph order, changed widths and rejection
of split UTF-8 or CRLF. In `checkMixedWrapped`, 20/10 px fonts and red/green paint produce 12/6/6 px advances after wrapping, but green/red/green visual order. The host checks three paint paths and actual pixels. The synthetic CFF maps two Hebrew scalars
to distinct original geometric outlines; the host checks pixels and C
queries after GC. These outlines are not a substitute for a real text font.
Use CTest `flashvm_fte_bidi_source` above; ABC/SWF/font are generated
from source.
