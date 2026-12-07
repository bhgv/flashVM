# XMLNode.toString

[Русский](../ru/XMLNode.toString.md)

Serialize this node and its descendants. Elements include start and end markup or an empty-element tag. Text and attribute characters are escaped.

## Syntax

```actionscript
toString():String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.toString()); // <item>Tea</item>
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.nodeValue](XMLNode.nodeValue.md) · [XML.parseXML](XML.parseXML.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#toString%28%29)
