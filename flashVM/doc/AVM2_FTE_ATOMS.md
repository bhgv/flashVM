# FTE logical atoms, word breaks and frozen lines

[Русский](AVM2_FTE_ATOMS.ru.md) · [TextLine](AVM2_SWF10_TEXT_LINE.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.md) · [Tutorial with registered face](../examples/actionscript/swf10_font_metrics/README.md)

A character index is not a glyph index. A supplementary scalar occupies two UTF-16 units, a combination may have several glyphs, and a ligature may represent several characters. The line compositor combines actual ordered HarfBuzz cluster intervals and joins any adjacent cluster split within a Unicode grapheme. The existing libunibreak classifier evaluates the **whole source leaf**, not the wrapped suffix, so a wrap within a word does not invent a word boundary. A tab has a real logical advance even though it has no painted outline. Consumed hard separators outside the shaped span have no atom.

The detached C result can own a separate atom table and outline. The TextLine adapter copies the atom rows to a private fixed numeric Vector traced through the line's managed record. Neither the font nor transient layout is retained. The scene uses the same native projection as other display objects; the line's contours do not depend on retaining the atom table.

## ActionScript reference (SWF 10)

Use a line from [TextBlock.createTextLine](AVM2_SWF10_TEXT_LINE.md). Atom indices start at zero within the line, while character indices refer to the current snapshot of the entire block. All dimensions below describe FlashVM's admitted horizontal logical geometry in pixels, not glyph ink boxes.

| Member | Result |
|---|---|
| `atomCount:int` | Read-only number of stored shaped atoms (including logical tabs and represented spaces). |
| `getAtomBounds(atomIndex:int):Rectangle` | New independent local logical box, x at cluster pen origin, y = −ascent, width = cluster advance, height = ascent + descent. |
| `getAtomCenter(atomIndex:int):Number` | Midpoint of logical advance on the baseline. |
| `getAtomTextBlockBeginIndex(atomIndex:int):int` | Inclusive UTF-16 start in the block. |
| `getAtomTextBlockEndIndex(atomIndex:int):int` | Exclusive UTF-16 end in the block. |
| `getAtomIndexAtCharIndex(charIndex:int):int` | Matching atom, or −1 for a character outside the stored shaped span (including hard breaks). |
| `getAtomIndexAtPoint(stageX:Number, stageY:Number):int` | Stage-coordinate hit in a logical box using the native inverse 2D/spatial projection. Half-open rectangles, zero-width atoms do not hit. Singular projection, nonfinite point and outside return −1. |
| `getAtomBidiLevel(atomIndex:int):int` | Actual resolved glyph-cluster embedding level. |
| `getAtomTextRotation(atomIndex:int):String` | Resolved rotate0 in the admitted horizontal profile. |
| `getAtomGraphic(atomIndex:int):DisplayObject` | Null in this character-only profile, which rejects GraphicElement. |
| `getAtomWordBoundaryOnLeft(atomIndex:int):Boolean` | Word boundary on the visual left: logical start for even levels, logical end for odd levels. The first atom of a wrapped LTR line need not begin a word. |

Invalid atom indices raise RangeError. STATIC rejects atom queries and atomCount with Error. Ordinary invalid and user-invalid lines keep their old atom and contour snapshots until replaced or frozen. Querying the old snapshot does not claim that it matches edited content. Rectangle values are new objects; modifying one never changes the snapshot. No GTK/system font search dependency is added.

## Validity and scene ownership

`validity:String` is read/write. Application code may mark valid lines invalid or assign a custom string (up to 16,384 counted UTF-8 bytes); a custom label may be replaced or restored to valid. Runtime edits overwrite attached labels with invalid. An invalid line cannot be restored by assignment; create a new line. Applications cannot set possiblyInvalid. A valid prefix is required before continuing composition. A custom label alone changes firstInvalidLine but does not invalidate later lines.

Setting static detaches the line, clears block and neighbor links, drops its atom metadata and invalidates any remaining suffix. The line's original native contours, display transform, guest children and userData remain, allowing persistent scene decoration without paragraph or atom ownership. A static line cannot change validity again. Null labels and forbidden transitions raise ArgumentError. Native work/resource errors propagate separately. Guest children can now be added/removed using ordinary DisplayObjectContainer methods; TextLine still has no public graphics pen.

## Bidirectional lines with paragraph context

The common FriBidi/HarfBuzz layout supplies glyphs in visual order and
their resolved levels. For each line, the atom
snapshot collects visual pen intervals, then enumerates their logical UTF-16
ranges; visual positions are not inferred by reversing characters. In
the native FlashVM profile rows have logical order even when x decreases.
Word-boundary-on-left uses the logical end for odd levels. Clusters must
remain contiguous in visual order and at one resolved level; a grapheme
split between clusters can merge only with adjacent geometry and a common
level. A single-face leaf or homogeneous group admits wraps and hard separators:
layout resolves the full current paragraph and shapes only the requested
line at its own width. Scalar, grapheme or CRLF splits are rejected. Mixed
faces or paints with bidi still require one complete one-line paragraph;
tabs and justification with nonzero levels are unsupported. A
nonzero base level uses the same composer with explicit RTL base direction.
Historical Player atom ordering and exact caret semantics in bidi are
not yet independently established.

[Source-only bidi tutorial](../examples/actionscript/swf10_font_metrics/BidiMovie.as)
checks mixed directions, real logical ranges, visual hit tests and the neutral hyphen's context
after wrapping; [host checks](../tests/avm2_fte_bidi_checks.hpp)
repeat C queries after GC and verify independently owned contour pixels.

## Internal C90 entry points

Include [fte_atoms.h](../src/avm2/fte_atoms.h) and [fte_line_chain.h](../src/avm2/fte_line_chain.h). These remain internal APIs. The interpreter and native JIT adapters use them; do not export them as a stable embedding ABI yet.

- `fvm_fte_compose_line_atoms(context, movie, element, start, width, fit, out, atoms)`: equivalent to the [detached line compositor](AVM2_FTE_LINE_LAYOUT.md), adding the caller-owned `FVM_FTEAtomTable *` output. Borrow rooted same-context input on the owner thread. Outputs must be unused storage; success with a composed line transfers two independently owned results. Complete/insufficient width transfer neither handle. Failures leave both outputs unchanged. No guest callbacks or scene writes. An atom snapshot rejects a start within a full-source grapheme even if it is at a scalar boundary.
- `fvm_fte_compose_line_bidi(context, movie, element, start, width, fit, base_level, out, atoms)`: explicit paragraph base level 0 or 1; ownership and transactional contract match compose_line_atoms. See paragraph-context admission above.
- `fvm_fte_atom_table_count(table)`, `fvm_fte_atom_table_get(table, index, out)`, `fvm_fte_atom_table_destroy(table)`: count (null yields zero), copy one row by index or destroy owned table (null allowed). Independent of the VM, immutable readers may share it until release. Dispose the line layout separately with [fvm_fte_line_layout_dispose](AVM2_FTE_MIXED_PAINT.md#native-c90-api).
- `fvm_fte_line_atom_count(context, line, out)` and `fvm_fte_line_atom(context, line, index, out)`: borrow rooted owner-local line; return count or copy a logical atom. [`FVM_FTEAtom`](../src/avm2/fte_atoms.h#L16) holds begin/end, x/y, width/height, word_boundary (0 or 1), and resolved bidi_level.
- `fvm_fte_line_atom_at_char(context, line, index, out)` and `fvm_fte_line_atom_at_point(context, line, stage_x, stage_y, out)`: use counted UTF-16 index or Stage pixels. [FVM_OK](../include/flashvm/flashvm.h#L44) sets a signed index or −1 for a miss. Budgeted work, no guest callbacks.
- `fvm_fte_set_line_validity(context, line, value)`: borrow rooted local line and counted String; copy non-context labels before publishing. See transitions above. [FVM_OK](../include/flashvm/flashvm.h#L44) updates line and block links consistently.

Scene queries and setter run on the owner thread. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects incompatible handles/indices/transitions and leaves outputs untouched. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) reports STATIC atom queries or unsupported layout/label; [FVM_ERROR](../include/flashvm/flashvm.h#L45) includes exhausted execution budget; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) denotes allocation failure. No partial result is published.

## Limits and related sources

The LTR profile admits an explicit leaf or [homogeneous group](AVM2_FTE_GROUP_LAYOUT.md); nonzero bidi levels are also admitted for wrapped lines in the single-face profile with no tabs or justification. Exact historical atom bounds (ink vs logical coverage), end-index behavior, line reuse and validity/error sequencing require a historical runtime oracle. No fake atom data for mixed content, no full possiblyInvalid/recreateTextLine reuse, no inline graphic or event mirror, [TextBlock-wide navigation](AVM2_FTE_BOUNDARY.md) covers the valid composed prefix. Font support is required for composition, but no new optional font dependency is introduced.

[Mixed font faces and sizes](AVM2_FTE_MIXED_FACES.md) are admitted with common shaping policy. [Mixed colors and opacity](AVM2_FTE_MIXED_PAINT.md) use distinct native paint paths; other mixed policies remain open.

[Atom snapshot builder](../src/avm2/fte_atoms_snapshot.cpp) · [Scene query implementation](../src/avm2/fte_atoms_scene.cpp) · [AS3 adapter](../src/avm2/fte_atom_methods.cpp) · [Original regression](../tests/avm2_fte_line_checks.hpp) · [TextLine reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextLine.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_atom_table_count` | function | [src/avm2/fte_atoms.h:136](../src/avm2/fte_atoms.h#L136) |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:138](../src/avm2/fte_atoms.h#L138) |
| `fvm_fte_atom_table_get` | function | [src/avm2/fte_atoms.h:137](../src/avm2/fte_atoms.h#L137) |
| `fvm_fte_compose_line_atoms` | function | [src/avm2/fte_atoms.h:36](../src/avm2/fte_atoms.h#L36) |
| `fvm_fte_compose_line_bidi` | function | [src/avm2/fte_atoms.h:127](../src/avm2/fte_atoms.h#L127) |
| `fvm_fte_line_atom` | function | [src/avm2/fte_atoms.h:149](../src/avm2/fte_atoms.h#L149) |
| `fvm_fte_line_atom_at_char` | function | [src/avm2/fte_atoms.h:150](../src/avm2/fte_atoms.h#L150) |
| `fvm_fte_line_atom_at_point` | function | [src/avm2/fte_atoms.h:151](../src/avm2/fte_atoms.h#L151) |
| `fvm_fte_line_atom_count` | function | [src/avm2/fte_atoms.h:148](../src/avm2/fte_atoms.h#L148) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `fvm_fte_set_line_validity` | function | [src/avm2/fte_line_chain.cpp:411](../src/avm2/fte_line_chain.cpp#L411) |
| `FVM_FTEAtom` | struct | [src/avm2/fte_atoms.h:16](../src/avm2/fte_atoms.h#L16) |
| `FVM_FTEAtomTable` | struct | [src/avm2/fte_atoms_snapshot.hpp:13](../src/avm2/fte_atoms_snapshot.hpp#L13) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
