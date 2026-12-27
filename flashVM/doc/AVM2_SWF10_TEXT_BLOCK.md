# SWF 10 · TextBlock and paragraph configuration

[Русский](AVM2_SWF10_TEXT_BLOCK.ru.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Runnable tutorial](../examples/actionscript/swf10_text_block/README.md)

TextBlock models the ownership and settings of a paragraph before visual line composition. It retains a root content element (a text, graphic or group). The configuration objects work without a device font, window system or FONTS. These classes and Vector.<TabStop> are admitted from SWF 10.

## Constructor and fields

```actionscript
TextBlock(content:ContentElement = null, tabStops:Vector.<TabStop> = null,
    textJustifier:TextJustifier = null, lineRotation:String = "rotate0",
    baselineZero:String = "roman", bidiLevel:int = 0,
    applyNonLinearFontScaling:Boolean = true,
    baselineFontDescription:FontDescription = null, baselineFontSize:Number = 12)
```

| Property | Type | Access and meaning |
| --- | --- | --- |
| content | ContentElement | Read/write: strong root reference or null. |
| tabStops | Vector.<TabStop> | Read/write: isolated deep snapshot, or null. |
| textJustifier | TextJustifier | Read/write: independent configuration copy. Constructor null selects SpaceJustifier("en"). |
| lineRotation | String | Read/write: rotate0, rotate90, rotate180, rotate270. |
| baselineZero | String | Read/write: named non-relative baseline. |
| bidiLevel | int | Read/write: nonnegative embedding level; composition accepts 0 or 1, nonzero resolved levels in a [line with paragraph context](AVM2_FTE_ATOMS.md). |
| applyNonLinearFontScaling | Boolean | Read/write: requested scaling policy. |
| baselineFontDescription | FontDescription | Read/write: retained descriptor or null. |
| baselineFontSize | Number | Read/write: nonnegative pixel size. |
| userData | * | Read/write: retained arbitrary value, initially null. |
| firstLine, lastLine, firstInvalidLine | TextLine | Read-only: null before any lines exist. |
| textLineCreationResult | String | Read-only: null before any line creation. |

The retained root must be concrete and have no parent or different owning block. Reassigning the same root is harmless. Assign null to detach it before moving it into another block or group. A rejected assignment preserves the previous root and links. Setting content changes neither its child identities nor their formatting. Strong GC links hold the root and block in both directions. Descendants locate the block through their parent chain; the logical start index counts UTF-16 code units in preceding subtrees, including the U+FDEF marker for each GraphicElement. Detached elements report null and -1. Editing the tree or replacing leaf text changes later indices immediately, with no cached stale offsets.

## TabStop

```actionscript
TabStop(alignment:String = "start", position:Number = 0,
    decimalAlignmentToken:String = "")
```

The three constructor fields are writable. Alignment is start, center, end or decimal. Position is a nonnegative pixel offset. The token is a counted string used for decimal alignment. [Tab composition](AVM2_FTE_START_TABS.md) consumes explicit START/CENTER/END/DECIMAL positions; the [anchor contract](FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.md) describes token and positioning limits. TextBlock requires strictly increasing positions and concrete non-null TabStop entries. Both assignment and retrieval copy the vector and every tab record; changing a returned object never mutates the block. The independent vector retains the ordinary typed Vector behavior.

## TextJustifier, SpaceJustifier and EastAsianJustifier

```actionscript
SpaceJustifier(locale:String = "en", lineJustification:String = "unjustified",
    letterSpacing:Boolean = false)
EastAsianJustifier(locale:String = "ja", lineJustification:String = "allButLast",
    justificationStyle:String = "pushInKinsoku")
TextJustifier.getJustifierForLocale(locale:String):TextJustifier
clone():TextJustifier
```

TextJustifier is abstract; concrete instances retain read-only locale and writable lineJustification (unjustified, allButLast, allIncludingLast). SpaceJustifier adds writable letterSpacing. EastAsianJustifier adds writable justificationStyle (pushInKinsoku, pushOutOnly, prioritizeLeastAdjustment). Locale must be a non-null string at least two UTF-16 units long. The factory uses the primary ja/zh/ko subtag for EastAsianJustifier and SpaceJustifier otherwise. Clone preserves the concrete type and all SWF 10 fields; its edits do not affect the source. TextBlock clones the justifier on input and output, rejecting a null setter value in the admitted profile.

Incompatible typed operands give TypeError; invalid options, negative positions/size/level, invalid locale, unsorted tabs and occupied roots give ArgumentError. Native read-only or unknown fields are not dynamic properties.

## Internal C integration

[fte_block.h](../src/avm2/fte_block.h) declares [`fvm_fte_block_content`](../src/avm2/fte_block.cpp#L10) (context, rooted block, rooted replacement) and [`fvm_fte_content_location`](../src/avm2/content_group_tree.cpp#L391) (context, rooted element, block output, long index output). Both run on the owner thread; the former commits prepared edges without allocating or calling guest code. The latter counts preceding subtrees using the existing bounded group traversal. [`FVM_OK`](../include/flashvm/flashvm.h#L44) indicates a published result; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid ownership or input; [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) and [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) represent work/size or allocation failure. Error leaves output values unchanged. The new header is internal, not an exported SDK ABI.

[Configuration](../src/avm2/fte_config.cpp) · [deep tab snapshots](../src/avm2/fte_tabs.cpp) · [ownership](../src/avm2/fte_block.cpp) · [logical location](../src/avm2/content_group_tree.cpp) · [direct native/GC regression](../tests/avm2_group_tree.cpp). Interpreter and native JIT dispatch through the same native methods and managed slots.

## Remaining compatibility

[Native TextLine display](AVM2_SWF10_TEXT_LINE.md) uses the [compositor](AVM2_FTE_LINE_LAYOUT.md) for the explicit horizontal leaf or [homogeneous group](AVM2_FTE_GROUP_LAYOUT.md) profile. Creation, release, line lookup and invalidation are implemented; [TextLine atom queries and word boundaries](AVM2_FTE_ATOMS.md) are implemented for the current single-leaf profile; [TextBlock-wide boundary navigation](AVM2_FTE_BOUNDARY.md) is implemented for valid composed single-leaf coverage; advanced tabs and complex justification remain open; [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.md) handles allButLast/allIncludingLast for one-style LTR paragraphs. Later AIR/Flash properties and recreateTextLine are not admitted. Exact historical errors and compatibility still require an oracle.

[Mixed font faces and sizes](AVM2_FTE_MIXED_FACES.md) are admitted with common shaping policy. [Mixed colors and opacity](AVM2_FTE_MIXED_PAINT.md) use distinct native paint paths; other mixed policies remain open.

Public reference signatures: [TextBlock](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html), [TabStop](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TabStop.html), [TextJustifier](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextJustifier.html), [SpaceJustifier](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/SpaceJustifier.html), [EastAsianJustifier](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/EastAsianJustifier.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_block_content` | function | [src/avm2/fte_block.cpp:10](../src/avm2/fte_block.cpp#L10) |
| `fvm_fte_content_location` | function | [src/avm2/content_group_tree.cpp:391](../src/avm2/content_group_tree.cpp#L391) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
