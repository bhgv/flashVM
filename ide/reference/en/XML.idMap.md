# XML.idMap

[Русский](../ru/XML.idMap.md)

Look up elements by parsed id attributes. A subsequent parse replaces an entry with the same ID.

## Syntax

```actionscript
idMap:Object
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes XML.idMap in SWF 8.

## Example

```actionscript
var document = new XML();
document.parseXML("<root><item id='chosen'/></root>");
trace(document.idMap.chosen.nodeName); // item
```

## See also

[XML](XML.md) · [XML.parseXML](XML.parseXML.md) · [XMLNode.attributes](XMLNode.attributes.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#idMap)
