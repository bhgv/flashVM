# XMLNode.parentNode

[Русский](../ru/XMLNode.parentNode.md)

Read the containing node. Detached nodes have no parent.

## Syntax

```actionscript
parentNode:XMLNode
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.parentNode.nodeName); // list
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.removeNode](XMLNode.removeNode.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#parentNode)
