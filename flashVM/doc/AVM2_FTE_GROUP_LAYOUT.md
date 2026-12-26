# Homogeneous GroupElement line composition (SWF 10)

[Русский](AVM2_FTE_GROUP_LAYOUT.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Line layout](AVM2_FTE_LINE_LAYOUT.md) · [Block navigation](AVM2_FTE_BOUNDARY.md)

Use a GroupElement to edit a paragraph as a tree rather than concatenating the application model into a string. A nested group and its text records remain real managed objects with original parents and TextBlock links. The native compositor temporarily flattens only their **logical text** after validating the profile. It shapes that single text sequence using the shared locked ElementFormat, so a combining mark in a different leaf may participate in the same shaped atom. Soft wrapping and Unicode word boundaries use the complete sequence. Changing a descendant invalidates the block through the existing ownership links.

[Multiple font faces and sizes](AVM2_FTE_MIXED_FACES.md) now extend this original homogeneous profile when locale and shaping flags agree; [mixed paints](AVM2_FTE_MIXED_PAINT.md) are now supported.

## Supported and excluded cases

The group may be nested, includes empty text leaves, has default horizontal/automatic rotation, no independent group format, no mirror dispatcher, and no GraphicElement. In the homogeneous case all nonempty leaves can refer to one ElementFormat object. The extended multi-face profile checks the actual face selectors and shared policy without substituting the first leaf's font. The shared style must satisfy the existing [horizontal line profile](AVM2_FTE_LINE_LAYOUT.md). Bound the tree to 4096 visited nodes and the total input to 16,384 UTF-8 bytes before flattening; the compositor also checks its 4096-scalar limit. Empty groups can complete without a font. Mixed locale/flags, graphics, independent group formatting, nonhorizontal rotations, mirroring, complex bidi and full inter-element layout remain open.

ActionScript continues to use TextBlock.createTextLine, the existing query methods and the GroupElement editing APIs. No new public Flash class or member is introduced. A failed unsupported composition leaves the existing line chain unchanged. Previously invalidated line snapshots remain invalid; restore a supported format and compose a new line.

## Internal C90 entry

[fte_layout_source.h](../src/avm2/fte_layout_source.h):

`fvm_fte_layout_source(context, content, raw, leaf)`

- `context`: live owner context, called on its owner thread.
- `content`: rooted native TextElement or GroupElement, belonging to context.
- `raw`: caller-owned output slot for the full counted UTF-16 logical text encoded as a VM String, or null for a null direct TextElement.
- `leaf`: caller-owned output pointer for a borrowed representative TextElement; null for an empty source.

[FVM_OK](../include/flashvm/flashvm.h#L44) sets both outputs. A direct TextElement is borrowed without generating a new string; a group has its content validated and the composed logical string is context-owned. Root the returned string before another managed operation; keep content rooted to retain the representative. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects incompatible handles or bad links, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects unsupported group profiles or limits, [FVM_ERROR](../include/flashvm/flashvm.h#L45) and [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) cover work exhaustion and allocation failures. There are no guest invocations or tree mutations. The existing [fvm_fte_compose_line_atoms](../src/avm2/fte_atoms.h#L34), [fvm_fte_compose_line](../src/avm2/fte_line_layout.cpp#L374), [fvm_fte_line_at_char](../src/avm2/fte_line_chain.cpp#L354) and [fvm_fte_block_boundary](../src/avm2/fte_boundary.cpp#L187) consume the same source helper, so both execution modes and C callers use the same positions and graph.

## Example

In [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.md), create nested groups with A and its combining acute in separate leaves, and a final A in a third leaf; all share one format. The three UTF-16 units form two atoms; the first ends at index 2. Edit the final leaf, verify that the old line becomes invalid, set a different locale in a cloned format and verify composition rejects it. Restore the original format and recompose. The native test checks the detached atom table after GC.

[Group source helper](../src/avm2/fte_layout_source.cpp) · [Native line compositor](../src/avm2/fte_line_layout.cpp) · [Line chain](../src/avm2/fte_line_chain.cpp) · [C regression](../tests/avm2_fte_line_checks.hpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_block_boundary` | function | [src/avm2/fte_boundary.cpp:187](../src/avm2/fte_boundary.cpp#L187) |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:374](../src/avm2/fte_line_layout.cpp#L374) |
| `fvm_fte_compose_line_atoms` | function | [src/avm2/fte_atoms.h:34](../src/avm2/fte_atoms.h#L34) |
| `fvm_fte_layout_source` | function | [src/avm2/fte_layout_source.cpp:206](../src/avm2/fte_layout_source.cpp#L206) |
| `fvm_fte_line_at_char` | function | [src/avm2/fte_line_chain.cpp:354](../src/avm2/fte_line_chain.cpp#L354) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
