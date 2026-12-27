# FTE mixed font faces and sizes (SWF 10)

[Русский](AVM2_FTE_MIXED_FACES.ru.md) · [Group layout](AVM2_FTE_GROUP_LAYOUT.md) · [TextLine](AVM2_SWF10_TEXT_LINE.md)

A paragraph can contain text using different fonts or sizes. FTE now builds real logical font spans from the original ContentElement tree instead of rendering later leaves with the first leaf's face. The existing variable-height native text-layout engine, also used by TextField, performs wrapping, glyph shaping, and baseline placement for those spans. The TextLine snapshot receives actual glyph contours and per-cluster advances. Its ascent and descent are the maximum extents of the fonts on that line; an isolated suffix uses its own face metrics. For multiple span faces in the suffix the layout uses the maximum nonnegative face line gap as leading.

## Supported profile

Every nonempty leaf has an explicit locked ElementFormat accepted by the horizontal compositor. Adjacent runs with equal effective face family, variant, lookup, size and paint share a single span, including across leaf boundaries. Different faces or sizes use separate exact font handles (registered device or embedded CFF; no substitution). All runs share locale and shaping flags; [color and alpha may differ](AVM2_FTE_MIXED_PAINT.md); tracking, baseline shifts, group-specific format, inline graphics, complex bidi, rotation, mirrors and per-run shaping policies remain unsupported. The same 4096-node, 16,384-byte and 4096-scalar limits apply; at most 64 effective face spans. A font transition inside a Unicode grapheme or scalar rejects, even when starting later in the block. The ordinary line-chain, validity and navigation contracts remain in place.

## Internal shared interface

The existing C90 [layout-source entry](AVM2_FTE_GROUP_LAYOUT.md#internal-c90-entry) now accepts the styled multiple-face profile. The independent [fvm_fte_compose_line](../src/avm2/fte_line_layout.cpp#L429) and [fvm_fte_compose_line_atoms](../src/avm2/fte_atoms.h#L36) continue to own their output paths and tables; they share the internal [group run collector](../src/avm2/fte_layout_runs.hpp), which retains no new guest references. The caller roots the group and temporary String through layout creation. Each run stores its exclusive UTF-16 end and a borrowed native style request.

The [mixed layout builder](../src/avm2/fte_mixed_layout.cpp) converts run positions to validated byte offsets using the full-source Unicode classifier, opens each exact font of the full source (up to 64), and invokes the [one-line paragraph-context layout](../src/capi/text_layout_internal.hpp). It disposes of all font handles on every exit. The independent layout owns its glyph contours; the line and atom adapter remain common to the interpreter and JIT. Invalid mixed styles or cluster boundaries return [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) through the native C entry; missing faces and work/allocation failures propagate without publishing a partial line. Historical Flash Player parity for metrics across mixed faces requires an independent oracle.

Bidi wraps and different widths at each call are admitted. Resolve levels over the whole current paragraph and retain absolute glyph positions. Tabs and justification with nonzero levels are still refused. All exact group faces, including earlier spans, must be available during composition; no substitution.

## Example

In [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.md), use two A glyphs with the same paint but 20 px and 10 px font sizes. With the provided exact font source, the advances are 12 and 6 pixels. A line containing both has width 18, ascent 16 and descent 4. Wrapping at 12 pixels places the second glyph on a new line with ascent 8; the logical word remains one word. A combining sequence with a font change between base and mark is rejected rather than being split. The C host reads the complete mixed atom snapshot after GC.

[Run collector](../src/avm2/fte_layout_source.cpp) · [Mixed-face layout](../src/avm2/fte_mixed_layout.cpp) · [Native line adapter](../src/avm2/fte_line_layout.cpp) · [C regression](../tests/avm2_fte_line_checks.hpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:429](../src/avm2/fte_line_layout.cpp#L429) |
| `fvm_fte_compose_line_atoms` | function | [src/avm2/fte_atoms.h:36](../src/avm2/fte_atoms.h#L36) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
