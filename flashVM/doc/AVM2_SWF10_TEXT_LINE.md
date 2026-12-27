# TextLine — native FTE scene lines

[Русский](AVM2_SWF10_TEXT_LINE.ru.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.md) · [Detached compositor](AVM2_FTE_LINE_LAYOUT.md) · [Tutorial](../examples/actionscript/swf10_font_metrics/README.md)

A TextBlock is the logical paragraph owner; a TextLine is an actual DisplayObjectContainer produced from a snapshot of shaped glyphs, not an ordinary MovieClip or an em-box drawing. Use the line's baseline as its scene origin and place it with x/y. The existing display tree, transforms, native path renderer and GC retain the line and its immutable geometry. The interpreter and native JIT dispatch through the same bounded C entry points. Both the block and its lines have traced references to one another; removing a line from Stage alone does not release it from its block.

## ActionScript interface (SWF 10)

```as3
var block:TextBlock = new TextBlock(new TextElement("Hello", format));
var line:TextLine = block.createTextLine(null, 160);
if (line != null)
{
    line.x = 12;
    line.y = 30;
    addChild(line);
}
```

The format must be explicitly supplied; it becomes locked when attached to the element. Register or embed the requested face before composition. The tutorial uses an original CFF fixture and verifies both native and interpreted execution. No new GTK or OS font discovery dependency is introduced.

| Method | Parameters and behavior |
|---|---|
| `createTextLine(previousLine:TextLine=null, width:Number=1000000, lineOffset:Number=0, fitSomething:Boolean=false):TextLine` | Starts at zero with null, otherwise at the end of a valid line in this block with a valid prefix. Width is in pixels (0–1,000,000; negative down to −1,000,000 accepted only with fitSomething). [Offset](AVM2_FTE_START_TABS.md#offset-entry-and-geometry) positions the line origin relative to the tab grid; it does not move the display object. fitSomething allows one oversized first grapheme. On success publishes a new line and detaches the old suffix, if any. Returns null for complete or insufficient width. Insufficient width leaves existing lines intact. |
| `releaseLines(firstLine:TextLine, lastLine:TextLine):void` | Both endpoints must belong to this block, in chain order. Releases the inclusive range, clears each removed line's block/neighbor references, marks removed lines and surviving suffix invalid. Does not remove a displayed line from Stage. |
| `getTextLineAtCharIndex(charIndex:int):TextLine` | Zero-based UTF-16 index of current single-leaf content, including break units. Returns the valid line containing the index or null if not laid out/invalid. Index outside content raises RangeError. |
| `releaseLineCreationData():void` | No retained composition cache exists in this profile. Does not alter the chain, display, or glyph outlines. |

The block exposes firstLine, lastLine, firstInvalidLine and textLineCreationResult; the latter is success, emergency (forced wider line), insufficientWidth, complete, or null before composition/after invalidating edits. A malformed argument or range is rejected before altering the chain. Missing exact face or unsupported options raise a catchable Error. Work/resource failures are native failures; they are not reported as successful line creation.

## TextLine members

| Member | Interpretation |
|---|---|
| textBlock, previousLine, nextLine | Read-only managed links; null when released, or absent neighbor. |
| validity | Read/write: valid, invalid, user label, static. Runtime edits replace labels with invalid. STATIC detaches and releases atoms while preserving contours. [Transitions and atom queries](AVM2_FTE_ATOMS.md). |
| textBlockBeginIndex, rawTextLength | UTF-16 start and count consumed; includes hard-break units. |
| specifiedWidth, textWidth, unjustifiedTextWidth | Requested, actual and natural logical widths in pixels; see [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.md). Not the display bounds. |
| ascent, descent, textHeight | Pixel metrics above/below the roman baseline; height is ascent + descent. |
| hasTabs, hasGraphicElement | Actual consumed tab flag; false for inline graphics in this text-only profile. |
| atomCount | Read-only number of shaped atoms; STATIC raises Error. [Atom methods](AVM2_FTE_ATOMS.md). |
| userData | Read/write managed payload. Does not trigger reflow. |
| MAX_LINE_WIDTH | Static constant, 1,000,000 pixels. |

Construct through TextBlock, not new TextLine(). This role exposes no public graphics pen and rejects writes to the restricted interactive/tab properties. The line can be placed in another display container; guest children use ordinary DisplayObjectContainer methods. [Atoms and validity](AVM2_FTE_ATOMS.md).

## Common internal C API

Include [fte_line_chain.h](../src/avm2/fte_line_chain.h). These are internal C90-compatible, owner-thread-only entry points, not yet stable SDK exports. Supply rooted, same-context objects, a rooted live movie for creation, and unused output storage. On success root or publish an object result before the next collection-capable call; no guest callbacks are invoked.

- `fvm_fte_create_text_line(context, movie, block, previous, width, offset, fit, out)`: previous is null or a valid member, fit is 0 or 1. [FVM_OK](../include/flashvm/flashvm.h#L44) sets out to a managed display node or null for a non-error creation outcome. The detached path is consumed into scene geometry and destroyed internally.
- `fvm_fte_release_lines(context, block, first, last)`: validated inclusive range; [FVM_OK](../include/flashvm/flashvm.h#L44) releases and invalidates as described above, leaving scene ownership untouched.
- `fvm_fte_line_at_char(context, block, index, out)`: validates a counted UTF-16 index and returns the valid matching managed line or null.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects incompatible handles/options/ranges. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48)/FVM_NOT_FOUND report unsupported shaping profiles or an unavailable exact face; [FVM_ERROR](../include/flashvm/flashvm.h#L45) includes exhausted execution budget. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) denotes failed native allocation. Outputs are assigned only on success. Chain/data validation precedes publication; no incremental layout cache is used. See [chain source](../src/avm2/fte_line_chain.cpp) and [display snapshot](../src/avm2/fte_line_display.cpp).

## Boundaries

An explicit TextElement or [homogeneous group](AVM2_FTE_GROUP_LAYOUT.md), horizontal roman LTR or [bidi with paragraph context](AVM2_FTE_ATOMS.md), default unhinted scaling path, no custom baseline font, SpaceJustifier ([interword profile](AVM2_FTE_SPACE_JUSTIFIER.md), no letter spacing), [default or explicit aligned tabs](AVM2_FTE_START_TABS.md); 16,384 UTF-8 bytes / 4,096 Unicode scalars per leaf. Other mixed policies and inline graphics, remaining justification modes, rotations, mixed-face wrapped and complex bidi, explicit baseline/font overrides remain unimplemented. [Atom queries, word boundaries and validity setter/STATIC](AVM2_FTE_ATOMS.md) are implemented for the admitted profile. [TextBlock-wide boundary navigation](AVM2_FTE_BOUNDARY.md) is available for valid composed coverage; mirror regions, exact incremental reuse and historical error ordering remain open. No claim of full Player 10 FTE compatibility.

[Mixed font faces and sizes](AVM2_FTE_MIXED_FACES.md) are admitted with common shaping policy. [Mixed colors and opacity](AVM2_FTE_MIXED_PAINT.md) use distinct native paint paths; other mixed policies remain open.

[Adobe AIR SDK TextLine reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextLine.html) · [TextBlock reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html).
[START/CENTER/END/DECIMAL stops](AVM2_FTE_START_TABS.md) work with positive/negative lineOffset in the horizontal LTR profile.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_create_text_line` | function | [src/avm2/fte_line_chain.cpp:292](../src/avm2/fte_line_chain.cpp#L292) |
| `fvm_fte_line_at_char` | function | [src/avm2/fte_line_chain.cpp:334](../src/avm2/fte_line_chain.cpp#L334) |
| `fvm_fte_release_lines` | function | [src/avm2/fte_line_chain.cpp:318](../src/avm2/fte_line_chain.cpp#L318) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
