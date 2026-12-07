# XML.addRequestHeader

[Русский](../ru/XML.addRequestHeader.md)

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
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML();
document.addRequestHeader("X-Example", "preview");
```

## See also

[XML](XML.md) · [XML.sendAndLoad](XML.sendAndLoad.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#addRequestHeader%28%29)
