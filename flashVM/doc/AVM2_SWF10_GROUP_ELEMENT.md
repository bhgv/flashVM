# SWF 10 · GroupElement

[Русский](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.md) · [Runnable tutorial](../examples/actionscript/swf10_group_element/README.md)

A final native subclass of ContentElement composes a tree of text, graphics and other groups before text layout. Use it for formatted paragraphs, inline media and editable mixed content. Styles of individual child elements are retained, not inherited from the group. Group format describes future inter-element boundaries; it is not line shaping. The class and typed vector are available in SWF 10 or later.

## Construction and ownership

```actionscript
GroupElement(elements:Vector.<ContentElement> = null,
    elementFormat:ElementFormat = null, eventMirror:EventDispatcher = null,
    textRotation:String = "rotate0")
```

The optional vector is copied; subsequent edits to the caller's vector cannot reorder the group. Null or empty input creates an empty group. Every child must be a non-null concrete ContentElement from the owner context, detached from any group or block, with no duplicates or cycles. A non-default rotation cannot be nested on a single ancestor path. A successful construction locks the supplied ElementFormat. Other arguments retain normal [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.md) semantics. ArgumentError rejects invalid relationships, rotations, or argument count; incompatible typed arguments are type errors. An unsuccessful edit leaves the existing graph and style state unchanged.

`elementCount:int` is read-only and counts immediate children. `rawText` concatenates descendant raw strings (null contributes zero units); `text` removes U+FDEF. Graphics contribute one marker. Both read the live tree; empty groups return empty strings. The `groupElement` edge points to the immediate parent or null; `textBlock` and `textBlockBeginIndex` read the [owning block and live logical index](AVM2_SWF10_TEXT_BLOCK.md), or null/-1 when detached. The parent and private child vector are strong, collector-visible edges. Retaining a child retains its parent and siblings. Dropping all external roots allows the collector to free the cycle.

## Methods

- [getElementAt](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT.md) — Read a direct child in insertion order.
- [getElementAtCharIndex](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT_CHAR_INDEX.md) — Locate the immediate child containing the raw UTF-16 position, including inline graphic markers. A nested group is returned as a unit.
- [getElementIndex](AVM2_GROUP_ELEMENT_GET_ELEMENT_INDEX.md) — Find a direct child by object identity, not text equality.
- [groupElements](AVM2_GROUP_ELEMENT_GROUP_ELEMENTS.md) — Insert a new group in place of a half-open range, preserving child identities and order.
- [ungroupElements](AVM2_GROUP_ELEMENT_UNGROUP_ELEMENTS.md) — Replace one nested group with its direct children in order; the old group becomes empty and detached.
- [mergeTextElements](AVM2_GROUP_ELEMENT_MERGE_TEXT_ELEMENTS.md) — Concatenate text from a nonempty half-open range into its first TextElement.
- [splitTextElement](AVM2_GROUP_ELEMENT_SPLIT_TEXT_ELEMENT.md) — Split one text leaf at a UTF-16 code-unit boundary and insert the new leaf immediately after it.
- [replaceElements](AVM2_GROUP_ELEMENT_REPLACE_ELEMENTS.md) — Replace a half-open range with detached content elements, copying the input vector.
- [setElements](AVM2_GROUP_ELEMENT_SET_ELEMENTS.md) — Replace all direct children with a snapshot of a detached typed vector; null clears the group.

## Shared C architecture

[Internal C90 header](../src/avm2/content_group.h) · [fvm_fte_group_text](../src/avm2/content_group.h#L20) · [fvm_fte_group_at_char](../src/avm2/content_group.h#L41) · [fvm_fte_group_replace](../src/avm2/content_group.h#L33) · [fvm_fte_group_edit](../src/avm2/content_group.h#L66).

C inputs: owner context, rooted GroupElement, output pointer; text takes visible=0/1; at_char takes a UTF-16 index; replace takes a half-open range and rooted typed vector or null; edit takes [FVM_FTEGroupEdit](../src/avm2/content_group.h#L47) and bounds/position as specified in the header. [FVM_OK](../include/flashvm/flashvm.h#L44) publishes a result, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) denotes bad input or relationships; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) in edit denotes a bad range. Work exhaustion returns [FVM_ERROR](../include/flashvm/flashvm.h#L45), allocation failure [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). On failure graph and out do not change. No callbacks or guest code, no external blocking. Interpreter and native JIT reach the same adapter.

[Storage](../src/avm2/content_storage.hpp) · [traversal](../src/avm2/content_group_tree.cpp) · [edit](../src/avm2/content_group_edit.cpp) · [range operations](../src/avm2/content_group_ranges.cpp) · [adapter](../src/avm2/content_group_members.cpp) · [native test](../tests/avm2_group_tree.cpp).

## Limits

[Native TextLine](AVM2_SWF10_TEXT_LINE.md) supports a single leaf and [homogeneous nested groups](AVM2_FTE_GROUP_LAYOUT.md); inter-element styling, mixed formats and mirrored events remain open. Split boundaries, empty grouping, rotation/style transfer, userData, exact ArgumentError IDs and validation order describe FlashVM's contract, not verified historical Player behavior. Signatures were compared with the [public GroupElement reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/GroupElement.html).

[Mixed font faces and sizes](AVM2_FTE_MIXED_FACES.md) are admitted with common shaping policy. [Mixed colors and opacity](AVM2_FTE_MIXED_PAINT.md) use distinct native paint paths; other mixed policies remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_group_at_char` | function | [src/avm2/content_group.h:41](../src/avm2/content_group.h#L41) |
| `fvm_fte_group_edit` | function | [src/avm2/content_group.h:66](../src/avm2/content_group.h#L66) |
| `fvm_fte_group_replace` | function | [src/avm2/content_group.h:33](../src/avm2/content_group.h#L33) |
| `fvm_fte_group_text` | function | [src/avm2/content_group.h:20](../src/avm2/content_group.h#L20) |
| `FVM_FTEGroupEdit` | enum | [src/avm2/content_group.h:47](../src/avm2/content_group.h#L47) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
