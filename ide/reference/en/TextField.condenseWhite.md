# TextField.condenseWhite

[Русский](../ru/TextField.condenseWhite.md)

Collapse ordinary whitespace while parsing later `htmlText` assignments. New fields use false.

## Syntax

```actionscript
field.condenseWhite:Boolean
```

## Result and errors

Set true before assigning markup. In SWF 8, collapse can span tags and drops leading whitespace at a line start. SWF 7 collapses within text nodes. Explicit HTML breaks and entities keep their meaning.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `Red blue`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.condenseWhite = true;
field.htmlText = "Red   blue";
trace(field.text);
```

[TextField](TextField.md) · [TextField.html](TextField.html.md) · [TextField.htmlText](TextField.htmlText.md) · [TextField.multiline](TextField.multiline.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2114) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#condenseWhite)
