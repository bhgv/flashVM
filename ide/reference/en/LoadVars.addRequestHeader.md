# LoadVars.addRequestHeader

[Русский](../ru/LoadVars.addRequestHeader.md)

Store a custom header for the next outgoing data request. A later assignment of the same name replaces it case-insensitively.

## Syntax

```actionscript
addRequestHeader(header:Object, headerValue:String):Void
```

## Parameters

- `header` — Header name, or an array of alternating names and values. Native framing headers are handled by the provider.
- `headerValue` — Value for the single-name form. Use the array entries instead in the array form.

## Result and behavior

FlashVM rejects reserved names and control characters when constructing outgoing headers. Cross-origin custom headers require permission from the target.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

```actionscript
var form = new LoadVars();
form.addRequestHeader("X-Example", "preview");
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#addRequestHeader%28%29)
