# TextField.htmlText

[Русский](../ru/TextField.htmlText.md)

Read or replace field content using Flash text markup. Set `html` true before assigning markup.

## Syntax

```actionscript
field.htmlText:String
```

## Result and errors

FlashVM supports font faces, sizes and colors, bold, italic, underlining, paragraphs, breaks, common entities and additional constructs described in the authored-text guide. Available fonts constrain rendering. With HTML disabled the value is stored literally. CSS, inline images and exact historical HTML serialization are outside this renderer's current coverage.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `Ready & set`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.htmlText = "<font color='#346799'>Ready</font> &amp; set";
trace(field.text);
```

[TextField](TextField.md) · [TextField.html](TextField.html.md) · [TextField.condenseWhite](TextField.condenseWhite.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [TextField.text](TextField.text.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_html.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#htmlText)
