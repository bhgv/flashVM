# XMLNode.appendChild

[Русский](../ru/XMLNode.appendChild.md)

Place the node at the end of the parent's children. Appending an attached node moves it from its previous position.

## Syntax

```actionscript
appendChild(newChild:XMLNode):Void
```

## Parameters

- `newChild` — Node to move or attach under this node.

## Result and behavior

Child lists, sibling pointers and parent pointers update together. Attaching an ancestor would form a cycle and is rejected.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var extra = document.createElement("more");
root.appendChild(extra);
trace(root.lastChild.nodeName); // more
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.insertBefore](XMLNode.insertBefore.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#appendChild%28%29)
