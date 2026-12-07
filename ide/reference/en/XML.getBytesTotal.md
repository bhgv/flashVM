# XML.getBytesTotal

[Русский](../ru/XML.getBytesTotal.md)

Return the expected response byte count when known. A zero total can indicate an unknown length.

## Syntax

```actionscript
getBytesTotal():Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

Put catalog.xml beside the movie, for example a document with a catalog root element, and enable resource loading.

```actionscript
var document = new XML();
document.onLoad = function(ok) { trace(document.getBytesTotal()); };
document.load("catalog.xml");
```

## See also

[XML](XML.md) · [XML.load](XML.load.md) · [XML.getBytesLoaded](XML.getBytesLoaded.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#getBytesTotal%28%29)
