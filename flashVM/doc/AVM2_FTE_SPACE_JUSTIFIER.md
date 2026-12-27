# SpaceJustifier: interword layout

[Русский](AVM2_FTE_SPACE_JUSTIFIER.ru.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.md) · [TextLine](AVM2_SWF10_TEXT_LINE.md) · [Tutorial](../examples/actionscript/swf10_space_justifier/README.md)

A TextBlock can compose left-to-right text by distributing extra horizontal
space between independent ordinary U+0020 glyphs. This is native FlashVM layout:
interpreter and JIT both call the same C entry and the same shaping/placement engine,
not an ActionScript approximation or a second renderer.

## Admission

Set `block.textJustifier = new SpaceJustifier("en", "allButLast", false)`.
The existing copy-on-assignment and validity rules remain in effect. The admitted
`lineJustification` values are:

| Mode | Effect |
|---|---|
| unjustified | Keep ordinary layout and positions. |
| allButLast | Expand interword spaces of all nonfinal block lines, including a hard break followed by more text; the last line stays natural. |
| allIncludingLast | Also expand the final line, if it has an eligible interword gap. |

The supported profile admits exact mixed fonts, sizes and paints under a common
shaping policy, horizontal roman baseline, LTR level zero, no letter spacing or tabs.
CRLF consumes two UTF-16 units; a terminal separator belongs to the final content line. A word with no
eligible gap stays natural; overwide indivisible clusters do not shrink. Leading
spaces are retained and trailing ordinary spaces are zero-width atoms when justification
is selected. The natural metric is measured after this trailing-space policy and before
expansion. This is an interword policy, not Adobe's complete algorithm. Letter expansion, custom spacing limits, EastAsianJustifier, mixed shaping policies and
historical Player comparison remain open. The public native JUSTIFY still
leaves each paragraph-final line natural; only FTE allButLast uses the entire TextBlock.

`TextLine.textWidth` reports the placed logical width in pixels;
`unjustifiedTextWidth` is the natural logical width from the same shaped line, not
the ink bounds. Both the atom table and outline use the placed positions, so hit
queries and drawing agree. No scaling of glyph outlines is used.

## Native calls

- [fvm_fte_compose_line_justified](FVM_FTE_COMPOSE_LINE_JUSTIFIED.md):
  internal C90 entry for the same TextElement and owned snapshots.
- [fvm_text_layout_line_unjustified_advance](FVM_TEXT_LAYOUT_LINE_UNJUSTIFIED_ADVANCE.md):
  public immutable native layout query.
- [Text layout justification](TEXT_JUSTIFY.md): shared native interword algorithm,
  also used outside FTE.

Reference behavior and names: [AIR SDK TextLine](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextLine.html)
and [AIR SDK text control](https://airsdk.dev/docs/development/text/using-the-flash-text-engine/controlling-text).

[AIR SDK LineJustification reference](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/LineJustification.html). Historical Player comparison is still required.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_compose_line_justified` | function | [src/avm2/fte_atoms.h:113](../src/avm2/fte_atoms.h#L113) |
| `fvm_text_layout_line_unjustified_advance` | function | [include/flashvm/text_layout.h:200](../include/flashvm/text_layout.h#L200) |
<!-- source-links:end -->
