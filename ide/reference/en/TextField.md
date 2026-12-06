# TextField

[Русский](../ru/TextField.md)

TextField displays a label, paragraph or editable text inside a MovieClip. Create the field with [createTextField](MovieClip.createTextField.md) or place it on an authored timeline. To allow editing, set its [type to input](TextField.type.md) and give it focus.

## Content and formatting

[Plain text](TextField.text.md) · [HTML](TextField.htmlText.md) · [Current format](TextField.setTextFormat.md) · [Format for new text](TextField.setNewTextFormat.md) · [TextFormat](TextFormat.md) · [Embedded fonts](TextField.embedFonts.md)

## Viewport and scrolling

[Wrapping](TextField.wordWrap.md) computes visual lines using the field width. In a fixed-height field, `scroll` is the one-based index of the first displayed line. `bottomScroll` identifies the last fully fitting line. The diagram shows a two-line viewport starting at line 2.

![TextField visual lines and viewport](../images/textfield-viewport-en.svg)

[Vertical scrolling](TextField.scroll.md) · [Horizontal scrolling](TextField.hscroll.md) · [Fit the field](TextField.autoSize.md) · [Text size](TextField.textHeight.md) · [Observe scrolling](TextField.onScroller.md)

## Input and indices

[Length](TextField.length.md), [range replacement](TextField.replaceText.md) and formatting use UTF-16 units. FlashVM's [caret](TextField.getCaretX.md) and [selection preview](TextField.setSelectionPreview.md) extensions use [Unicode scalar offsets](TextField.getScalarCount.md). A character beyond the basic multilingual plane occupies two UTF-16 units and one scalar.

[Variable binding](TextField.variable.md) · [User edits](TextField.onChanged.md) · [Restrict input](TextField.restrict.md) · [Replace a selection](TextField.replaceSel.md)

## Example

Run with a registered default font. Create a field at depth 12 and enter three lines. The field height fits one line. Scroll to the last line to see `3` in Output.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.scroll = field.maxscroll;
trace(field.scroll);
```

## Availability

Classic Flash Player 6 and later. FlashVM supports the AVM1 interface through SWF 8 in standalone and DisVM-paired players with the text library. Layout requires a registered or embedded font.

[FlashVM text model](../../../flashVM/doc/STANDARD_TEXT.md) · [Authored text](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Flash AS2 reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html)
