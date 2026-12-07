# escape

[Русский](../ru/escape.md)

Encode a string using Flash's legacy percent escapes. Use it for individual legacy data fields and decode with unescape.

## Syntax

```actionscript
escape(expression:String) : String
```

## Parameters

- `expression` — Original string to encode.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 5 through 8. The implementation is shared by the standalone and DisVM-paired players.

## Example

```actionscript
var encoded = escape("red blue");
trace(encoded); // red%20blue
trace(unescape(encoded)); // red blue
```

## See also

[unescape](unescape.md) · [getURL](getURL.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#escape%28%29)
