# TextBlock boundary navigation (SWF 10)

[Русский](AVM2_FTE_BOUNDARY.ru.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.md) · [TextLine atoms](AVM2_FTE_ATOMS.md)

A caret should not move between the surrogate halves of a supplementary character or through a composed grapheme. Font shaping may also merge several otherwise separate scalars. TextBlock's navigation uses the actual saved atom intervals of its valid lines, while word navigation classifies the full source with the same Unicode implementation and locale used during composition. It does not derive positions from glyph counts or treat every wrapped line as a new word.

## ActionScript calls

All four methods are instance methods of `flash.text.engine.TextBlock`. The parameter is a counted UTF-16 position, not an atom number, glyph number or byte offset.

| Signature | Result |
| --- | --- |
| `findNextAtomBoundary(afterCharIndex:int):int` | Closest stored atom or hard-separator edge strictly after the input. |
| `findPreviousAtomBoundary(beforeCharIndex:int):int` | Closest such edge strictly before the input. |
| `findNextWordBoundary(afterCharIndex:int):int` | Next Unicode word boundary in the full logical text. |
| `findPreviousWordBoundary(beforeCharIndex:int):int` | Previous Unicode word boundary in the full logical text. |

In FlashVM's admitted profile the input is in the inclusive interval 0..content.length. The terminal position is allowed; strict forward search at the terminal end or backward search at zero returns -1 when the corresponding line coverage is valid. Negative and over-length inputs raise RangeError. An empty, uncomposed or invalid region, including a search whose required result extends into an uncomposed suffix, raises Error. Word boundaries at the beginning and end of the source are included.

These operations do not create or alter lines. Runtime invalidation, application validity labels, released lines and frozen lines interrupt contiguous valid coverage. On a valid layout, a CRLF consumed outside a shaped span has an edge before and after the pair, but not between its characters. Soft wrapping does not introduce a word boundary. Current support is the horizontal explicitly formatted LTR TextElement or [homogeneous group](AVM2_FTE_GROUP_LAYOUT.md) profile, maximum 16,384 UTF-8 bytes / 4,096 scalars, with existing font support. Historical Flash Player endpoint/error details still need an independent oracle; the stated rules are the implemented profile, not a claim of exact historical parity.

[Mixed font faces and sizes](AVM2_FTE_MIXED_FACES.md) are admitted with common shaping policy. [Mixed colors and opacity](AVM2_FTE_MIXED_PAINT.md) use distinct native paint paths; other mixed policies remain open.

## Internal C90 entry

Declare the internal API with [fte_boundary.h](../src/avm2/fte_boundary.h). It is not a stable host ABI.

`fvm_fte_block_boundary(context, block, index, kind, out)`

- `context`: live owner context; call only in its owner thread.
- `block`: borrowed, rooted native TextBlock owned by context.
- `index`: signed UTF-16 position (0 through length).
- `kind`: [FVM_FTE_NEXT_ATOM](../src/avm2/fte_boundary.h#L17), [FVM_FTE_PREVIOUS_ATOM](../src/avm2/fte_boundary.h#L18), [FVM_FTE_NEXT_WORD](../src/avm2/fte_boundary.h#L19) or [FVM_FTE_PREVIOUS_WORD](../src/avm2/fte_boundary.h#L20).
- `out`: writable signed long; assigned only on success.

[FVM_OK](../include/flashvm/flashvm.h#L44) sets a boundary or -1; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects receiver, kind or range; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) signals absent valid layout coverage; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects other content profiles; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) and [FVM_ERROR](../include/flashvm/flashvm.h#L45) report allocation or work-budget failure. The call borrows all input, retains no new guest references and invokes no guest callbacks. Both interpreter and JIT reach the same native adapter.

## Example and related sources

Follow [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.md): compose an A plus a supplementary scalar followed by CRLF; next after position 2 is 3, next after 3 is 5. Wrap AAAA at a one-glyph width; word navigation rejects the incomplete prefix, then finds 4 after the final line is composed. A plus combining acute is one atom, and a temporary invalid label prevents navigation until it is restored.

[Navigation implementation](../src/avm2/fte_boundary.cpp) · [Shared classification](../src/avm2/fte_unicode_boundaries.cpp) · [Native adapter](../src/avm2/fte_line_methods.cpp) · [C regression](../tests/avm2_fte_line_checks.hpp) · [Historical signatures](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_block_boundary` | function | [src/avm2/fte_boundary.cpp:187](../src/avm2/fte_boundary.cpp#L187) |
| `FVM_FTE_NEXT_ATOM` | enum constant | [src/avm2/fte_boundary.h:17](../src/avm2/fte_boundary.h#L17) |
| `FVM_FTE_NEXT_WORD` | enum constant | [src/avm2/fte_boundary.h:19](../src/avm2/fte_boundary.h#L19) |
| `FVM_FTE_PREVIOUS_ATOM` | enum constant | [src/avm2/fte_boundary.h:18](../src/avm2/fte_boundary.h#L18) |
| `FVM_FTE_PREVIOUS_WORD` | enum constant | [src/avm2/fte_boundary.h:20](../src/avm2/fte_boundary.h#L20) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
