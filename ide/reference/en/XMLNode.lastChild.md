# XMLNode.lastChild

[Русский](../ru/XMLNode.lastChild.md)

Read the last child or null when the node has none.

## Syntax

```actionscript
lastChild:XMLNode
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
trace(root.lastChild.firstChild.nodeValue); // Coffee
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.firstChild](XMLNode.firstChild.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#lastChild)
