# unescape

[Русский](../ru/unescape.md)

Decode the percent-encoded text produced by escape. Percent escapes represent encoded text bytes.

## Syntax

```actionscript
unescape(string:String) : String
```

## Parameters

- `string` — Encoded text to decode.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 5 through 8. The implementation is shared by the standalone and DisVM-paired players.

## Example

```actionscript
trace(unescape("red%20blue")); // red blue
```

## See also

[escape](escape.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#unescape%28%29)
