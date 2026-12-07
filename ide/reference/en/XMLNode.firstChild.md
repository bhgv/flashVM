# XMLNode.firstChild

[Русский](../ru/XMLNode.firstChild.md)

Read the first child or null when the node has none.

## Syntax

```actionscript
firstChild:XMLNode
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
trace(root.firstChild.nodeName); // item
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.lastChild](XMLNode.lastChild.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#firstChild)
