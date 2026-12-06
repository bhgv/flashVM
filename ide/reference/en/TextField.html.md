# TextField.html

[Русский](../ru/TextField.html.md)

Choose how `htmlText` is interpreted. When true it accepts supported Flash HTML. When false it behaves as literal text.

## Syntax

```actionscript
field.html:Boolean
```

## Result and errors

Dynamic fields default to false. Set the flag, then assign `htmlText` to parse a new value. The `text` property continues to expose plain content.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `Ready`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.htmlText = "<u>Ready</u>";
trace(field.text);
```

[TextField](TextField.md) · [TextField.htmlText](TextField.htmlText.md) · [TextField.text](TextField.text.md) · [TextField.condenseWhite](TextField.condenseWhite.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2258) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#html)
