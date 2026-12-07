# XMLNode.insertBefore

[Русский](../ru/XMLNode.insertBefore.md)

Place a child immediately before a known child of this parent. This preserves the order of the other children.

## Syntax

```actionscript
insertBefore(newChild:XMLNode, insertPoint:XMLNode):Void
```

## Parameters

- `newChild` — Node to move or attach under this node.
- `insertPoint` — Child of the same parent that should follow the inserted node.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var marker = document.createElement("header");
root.insertBefore(marker, root.firstChild);
trace(root.firstChild.nodeName); // header
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [XMLNode.firstChild](XMLNode.firstChild.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#insertBefore%28%29)
