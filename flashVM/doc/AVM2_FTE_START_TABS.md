# FTE tab stops and anchors (SWF 10)

[Русский](AVM2_FTE_START_TABS.ru.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.md) · [Line layout](AVM2_FTE_LINE_LAYOUT.md) · [Atoms](AVM2_FTE_ATOMS.md)

The TextBlock tab configuration is now consumed by the native line compositor. For horizontal LTR lines, explicit START stops are pixel offsets measured from the line origin. The next stop must be strictly ahead of the current pen. If no explicit stop remains, FlashVM continues with 36 px increments from the last explicit position, or zero with no table. A tab adds a logical advance and an atom with no ink; it never creates a visible placeholder glyph. This uses the same wrap trial and final glyph composition in the interpreter and native JIT.

The [AIR SDK TextBlock reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html#tabStops) specifies a half-inch default interval after the explicit table; the exact continuation origin has not been compared against historical Flash Player. Since 0.2582 [CENTER, END and DECIMAL](FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.md) use the actual advances of the following tab field. A nonzero lineOffset shifts the tab grid independently of the line origin; local pen plus lineOffset is the position in the global grid.

## Configuration and limits

Assign a Vector.<TabStop> to a TextBlock. The block owns a deep copy; changing the original vector/its records has no effect. Assigning a new vector invalidates existing lines. In the admitted profile positions are finite, strictly increasing within [0,1000000] px; at most 64. Null and empty vectors use the default 36 px grid. A valid position 0 is skipped when the pen is already at 0. For a configured line, unsuitable alignment or extent returns an unsupported error without publishing a new line. The rest of the [FTE line and style profile](AVM2_FTE_LINE_LAYOUT.md) still applies.

The existing public native text-layout finite and periodic APIs retain their separate semantics. Only the internal combined grid supports explicit stops followed by repetition; the shared tab arithmetic is used by both wrapping and final shaping.

## Internal C90 entry

Header: [fte_atoms.h](../src/avm2/fte_atoms.h).

`fvm_fte_compose_line_start_tabs(context, movie, element, start, width, fit, stops, count, out, atoms)`

- `context`, `movie`, `element`, `start`, `width`, `fit`: same owner-thread rooted inputs, UTF-16 offset, width and fit policy as [fvm_fte_compose_line](AVM2_FTE_LINE_LAYOUT.md).
- `stops`: borrowed array of strictly increasing finite pixel positions; null allowed only with zero count. `count`: 0 through 64. The array need only live until the call returns; no borrowed array escapes.
- `out`: unused output storage for a detached line. `atoms`: pointer to unused output handle storage for the independent atom table.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes both outputs according to the existing success/complete/insufficientWidth outcomes. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects a malformed array or handles before composition; remaining shaping, work and resource errors follow the base API, with both outputs unchanged. Dispose the line via [`fvm_fte_line_layout_dispose`](../src/avm2/fte_line_layout.h#L102) and the table via [`fvm_fte_atom_table_destroy`](../src/avm2/fte_atoms.h#L138). No guest callbacks or modifications to the content graph.

## Offset entry and geometry

`fvm_fte_compose_line_tab_offset(context, movie, element, start, width, fit, stops, count, offset, out, atoms)`: the same C90 entry with independent `offset` in finite pixels, from -1,000,000 to +1,000,000. Positive offset places the beginning of the line further along the global grid. The compositor transforms explicit stops into local coordinates, discards those at or before the origin and uses the next 36 px stop if none remain. It does not move the TextLine display object, shift ordinary glyphs or subtract the offset from width. A translated position beyond the native extent is rejected with [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) instead of truncating the table. Offsets and output ownership remain independent on failure. The [origin helper](../src/avm2/fte_tab_origin.hpp) normalizes the grid without managed allocations.

## Example and checks

In [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.md), use a 20 px font with A advance 12 px and string A-tab-A-tab-A-tab-A. Stops 20 and 50 place the next letters at 20, 50 and 86; total width 98 px. Changing the supplied vector after construction does not affect the line. With lineOffset 6, the corresponding global stops become local 14, 44 and 80 px. The hard-line default grid also yields a tab endpoint at local x=30 rather than 36, with total width 42. The C host tests positive/negative, exact-stop and exhausted-grid origins. Replace the first stop with CENTER at 25 and the second with DECIMAL at 50 using token A: letters begin at 19 and 50, then 86, width 98. END at 25 starts the first letter after a tab at 13. See the [anchor contract](FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.md) for missing tokens, collisions and limitations. The C host separately checks the synthetic tab atom (advance 8 px) and invalid grid outputs, plus seven arithmetic cases covering finite/periodic stops and resource extent.

[Tab configuration adapter](../src/avm2/fte_tabs.cpp) · [Arithmetic helper](../src/capi/text_layout_tab_grid.hpp) · [Shaping](../src/capi/text_layout_shape.inc) · [C regression](../tests/avm2_fte_tab_checks.hpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:138](../src/avm2/fte_atoms.h#L138) |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:429](../src/avm2/fte_line_layout.cpp#L429) |
| `fvm_fte_compose_line_start_tabs` | function | [src/avm2/fte_atoms.h:50](../src/avm2/fte_atoms.h#L50) |
| `fvm_fte_compose_line_tab_offset` | function | [src/avm2/fte_atoms.h:62](../src/avm2/fte_atoms.h#L62) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
