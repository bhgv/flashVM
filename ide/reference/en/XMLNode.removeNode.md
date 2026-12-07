# XMLNode.removeNode

[Русский](../ru/XMLNode.removeNode.md)

Detach this node from its parent. The node stays usable through any retained script reference.

## Syntax

```actionscript
removeNode():Void
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
item.removeNode();
trace(root.childNodes.length); // 1
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.parentNode](XMLNode.parentNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#removeNode%28%29)
