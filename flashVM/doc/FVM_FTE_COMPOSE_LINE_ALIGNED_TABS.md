# fvm_fte_compose_line_aligned_tabs

[Русский](FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.ru.md) · [Tab grid guide](AVM2_FTE_START_TABS.md) · [Line layout](AVM2_FTE_LINE_LAYOUT.md)

Compose a detached first TextLine and atom table using the shaped logical
advance of each tab-separated field. This internal C90 entry in
[fte_atoms.h](../src/avm2/fte_atoms.h) is shared by the TextBlock native
adapter, interpreter and JIT, not a separately installed public ABI.

## Syntax

```c
FVM_Result fvm_fte_compose_line_aligned_tabs(
    FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit,
    const double *stops, const FVM_TextTabAlignment *alignments,
    size_t count, double offset, FVM_FTELineLayout *out,
    FVM_FTEAtomTable **atoms);
```

## Arguments

| Argument | Meaning |
| --- | --- |
| context, movie | Same live owning context and movie as the base compositor. |
| element | Rooted TextElement or admitted styled GroupElement in that context. |
| start | UTF-16 index of a valid scalar boundary; never split CRLF. |
| width, fit | Available width 0–1,000,000 px; fit 0 rejects an oversized first grapheme, 1 permits it. |
| stops, count | Borrowed finite strictly increasing positions in [0,1,000,000] px, 0–64 entries. Null only when count is zero. |
| alignments | Null means START for all stops, otherwise a parallel array of count descriptors. |
| offset | Independent grid origin displacement, –1,000,000 to +1,000,000 px. The TextLine itself is not moved. |
| out, atoms | Unused output storage and output handle pointer, both required. |

The [descriptor](../src/capi/text_layout_tab_alignment.h) has a numeric
anchor ([`FVM_TEXT_TAB_START`](../src/capi/text_layout_tab_alignment.h#L16), [`FVM_TEXT_TAB_CENTER`](../src/capi/text_layout_tab_alignment.h#L17), [`FVM_TEXT_TAB_END`](../src/capi/text_layout_tab_alignment.h#L18) or
[`FVM_TEXT_TAB_DECIMAL`](../src/capi/text_layout_tab_alignment.h#L19)). For DECIMAL, token is a counted valid UTF-8 string of
at most [`FVM_TEXT_TAB_MAX_TOKEN_BYTES`](../src/capi/text_layout_tab_alignment.h#L9) (64) bytes; token_size counts bytes, not
UTF-16 units. Null with zero bytes and an empty token both designate end.
Reject embedded NUL, tabs and hard separators. Other alignments require
null token and zero size. Each descriptor and token is borrowed until return,
not retained in the output.

## Result, ownership and errors

[`FVM_OK`](../include/flashvm/flashvm.h#L44) transfers the independent path, optional paint runs and atom table
on the successful-line outcome. COMPLETE and INSUFFICIENT_WIDTH transfer
no owned handles. Free the line using [`fvm_fte_line_layout_dispose`](../src/avm2/fte_line_layout.h#L102) and table
using [`fvm_fte_atom_table_destroy`](../src/avm2/fte_atoms.h#L138), independently. Failure leaves both output
locations untouched. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers malformed handles, grid,
anchor and token. [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) covers unsupported style or shaping
cluster, translated extent and work limits; [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) covers a missing
exact font, [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) allocation failure. Other execution limits
propagate from the base compositor.

Call on the owner thread, retaining all managed inputs through the call.
No guest callback, display mutation, asynchronous operation or borrowed
token escape. Font support is required for composition; missing font
backend returns [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) for an otherwise admitted nonempty source.

## Geometry and example

The field spans from one tab to the next tab or the end of the trial line.
Its anchor is zero, half its logical advance, its trailing pen, or the
logical pen at the first literal token match. A missing token uses the
trailing pen. If the matching start has no independent shaping cluster,
reject rather than estimate its position. Skip an explicit position if
it would put the next glyph pen at or before the current pen. After all
explicit positions, repeat START every 36 px from the last position.

For a 12 px A glyph, A-tab-AA with CENTER at 40 and no offset has tab
advance 16, subsequent letter positions 28 and 40, and total width 52.
With END the start is 16 and total width 40. See the [AS3 tutorial and
post-GC host probes](../examples/actionscript/swf10_font_metrics/README.md).
The [native geometry tests](../tests/avm2_fte_aligned_tab_checks.hpp) additionally
exercise a counted Cyrillic/Latin token, collisions, empty and missing
token, wrapping and the periodic tail. Historical Player behavior for
collision rules, missing tokens and continuation origin remains unverified.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2Movie` | struct | [src/avm2/initializer.hpp:333](../src/avm2/initializer.hpp#L333) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:138](../src/avm2/fte_atoms.h#L138) |
| `fvm_fte_compose_line_aligned_tabs` | function | [src/avm2/fte_atoms.h:82](../src/avm2/fte_atoms.h#L82) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `FVM_FTEAtomTable` | struct | [src/avm2/fte_atoms_snapshot.hpp:13](../src/avm2/fte_atoms_snapshot.hpp#L13) |
| `FVM_FTELineLayout` | struct | [src/avm2/fte_line_layout.h:30](../src/avm2/fte_line_layout.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_TEXT_TAB_CENTER` | enum constant | [src/capi/text_layout_tab_alignment.h:17](../src/capi/text_layout_tab_alignment.h#L17) |
| `FVM_TEXT_TAB_DECIMAL` | enum constant | [src/capi/text_layout_tab_alignment.h:19](../src/capi/text_layout_tab_alignment.h#L19) |
| `FVM_TEXT_TAB_END` | enum constant | [src/capi/text_layout_tab_alignment.h:18](../src/capi/text_layout_tab_alignment.h#L18) |
| `FVM_TEXT_TAB_MAX_TOKEN_BYTES` | macro / define | [src/capi/text_layout_tab_alignment.h:9](../src/capi/text_layout_tab_alignment.h#L9) |
| `FVM_TEXT_TAB_START` | enum constant | [src/capi/text_layout_tab_alignment.h:16](../src/capi/text_layout_tab_alignment.h#L16) |
| `FVM_TextTabAlignment` | struct | [src/capi/text_layout_tab_alignment.h:25](../src/capi/text_layout_tab_alignment.h#L25) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
