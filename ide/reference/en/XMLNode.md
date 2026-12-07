# XMLNode

[Русский](../ru/XMLNode.md)

Represent one element or text node and its position in the XML tree. Detached nodes can be assembled before insertion.

## Syntax

```actionscript
XMLNode(type:Number, value:String)
```

## Parameters

- `type` — 1 for an element or 3 for text.
- `value` — Qualified name for an element, literal text for a text node.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var element = new XMLNode(1, "item");
var label = new XMLNode(3, "Tea");
element.appendChild(label);
trace(element.toString());
```

## See also

[XMLNode.nodeType](XMLNode.nodeType.md) · [XML.createElement](XML.createElement.md) · [XML.createTextNode](XML.createTextNode.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html)
