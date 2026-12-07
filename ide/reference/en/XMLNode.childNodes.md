# XMLNode.childNodes

[Русский](../ru/XMLNode.childNodes.md)

Read the live child Array in document order. Use tree methods to change the structure so all links stay consistent.

## Syntax

```actionscript
childNodes:Array
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
trace(root.childNodes.length); // 2
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [XMLNode.removeNode](XMLNode.removeNode.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#childNodes)
