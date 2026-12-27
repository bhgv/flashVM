# FTE mixed color and opacity (SWF 10)

[Русский](AVM2_FTE_MIXED_PAINT.ru.md) · [Mixed faces](AVM2_FTE_MIXED_FACES.md) · [Line layout](AVM2_FTE_LINE_LAYOUT.md) · [Atoms](AVM2_FTE_ATOMS.md)

A TextBlock may now render a styled paragraph with different RGB fills and alpha values. Each text leaf retains its own locked ElementFormat and original GroupElement links. The shared C compositor uses real glyph outlines, not rectangles or colored labels. It groups adjacent identical face/color/alpha requests into shaping runs, checks the complete text's grapheme boundaries, then copies the line's actual shaped contours into paint paths in draw order. A paint transition does not change the UTF-16 indices or word boundaries. The native display object copies these paths into the normal Graphics scene, so GC, reflow, transforms, clipping and rendering use the existing scene path.

A visual bidi run may cross a logical paint boundary more than once. The same color can therefore occur in several separately owned paint records in draw order; absolute source clusters choose the correct color rather than logical span order.

## Profile

Locale and shaping flags must still agree. The 64-run, 4096-node, 16,384-byte and 4096-scalar limits from [mixed faces](AVM2_FTE_MIXED_FACES.md) remain. A transition in color, opacity or face inside a grapheme is rejected; painting an individual portion of a ligature or combining sequence is not supported. Cross-run ligatures and kerning are not promised. Inline graphics, independent group styles, mirrors, complex bidi, custom tabs and per-run shaping policies remain open. No historical Player oracle is available for mixed-run pixel/metrics equivalence.

## Native C90 API

Header: [fte_line_layout.h](../src/avm2/fte_line_layout.h). Internal to FlashVM; no additional library or guest API needed. The interpreter and JIT use the same compositor and display adapter.

- `fvm_fte_compose_line(context, movie, element, start, width, fit, out)`: see [full compositor contract](AVM2_FTE_LINE_LAYOUT.md). Success transfers an independent aggregate path, and when necessary a separate table of owned paint paths. The aggregate describes all glyph geometry, not the colors. `color` and `alpha` describe the initial run of this line, not all of its ink.
- `fvm_fte_line_paint_count(line)`: number of drawable paint records, including records with empty paths; null or no completed line yields zero. A single-paint snapshot borrows the aggregate without allocating a second copy.
- `fvm_fte_line_paint(line, index, out)`: `line` is a live detached snapshot, `index` is zero-based draw order, and `out` is caller-owned view storage. On [FVM_OK](../include/flashvm/flashvm.h#L44) the RGB value, normalized alpha [0,1] and read-only borrowed path are returned. Invalid index/null output returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) without modifying out. The view and its path expire when line is disposed. No context or guest invocation.
- `fvm_fte_line_layout_dispose(line)`: releases all owned geometry and resets the two handles; null and repeated calls are harmless. Do not copy the owning struct or free any borrowed path yourself. This replaces direct destruction of `line.path` for current callers. The optional [atom table](AVM2_FTE_ATOMS.md) has its own independent destruction API.

These functions do not block or require a font after composition. Read-only detached snapshots may be read concurrently; the owner must exclude concurrent disposal and not mutate their paths. All managed composition must run in the owner thread.

## Example and verification

In [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.md), clone a locked format, set one leaf to red with alpha 1 and the other to green with alpha 0.5. Compose AA at 20 px, then wrap at 12 px. The 24 px line has two 12 px atoms. The second wrapped line uses green, not red, and the previous scene snapshot remains independent. The native C test checks individual triangle contour hit tests, failed index preservation, disposal, suffix paint and actual RGBA8 scene samples after GC.

[Ink snapshot and accessors](../src/avm2/fte_line_paints.cpp) · [scene adapter](../src/avm2/fte_line_display.cpp) · [C regression](../tests/avm2_fte_paint_checks.hpp).

In [BidiMovie](../examples/actionscript/swf10_font_metrics/BidiMovie.as) the wrapped hyphen remains red and its neighbors green. Two logical spans produce three visual green/red/green records. The C host checks RGB/alpha and actual pixels in each outline after GC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:429](../src/avm2/fte_line_layout.cpp#L429) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `fvm_fte_line_paint` | function | [src/avm2/fte_line_layout.h:95](../src/avm2/fte_line_layout.h#L95) |
| `fvm_fte_line_paint_count` | function | [src/avm2/fte_line_layout.h:90](../src/avm2/fte_line_layout.h#L90) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
<!-- source-links:end -->
