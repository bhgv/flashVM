# XMLNode.hasChildNodes

[Русский](../ru/XMLNode.hasChildNodes.md)

Return true if the node has at least one child. Text children count as children.

## Syntax

```actionscript
hasChildNodes():Boolean
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.hasChildNodes()); // true
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [XMLNode.firstChild](XMLNode.firstChild.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#hasChildNodes%28%29)
