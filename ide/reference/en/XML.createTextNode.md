# XML.createTextNode

[Русский](../ru/XML.createTextNode.md)

Create a detached text node from literal contents. XML metacharacters are escaped when serialized.

## Syntax

```actionscript
createTextNode(value:String):XMLNode
```

## Parameters

- `value` — Text before XML escaping.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML();
var item = document.createElement("item");
item.appendChild(document.createTextNode("Tea & milk"));
document.appendChild(item);
trace(document.toString());
```

## See also

[XML](XML.md) · [XML.createElement](XML.createElement.md) · [XMLNode.nodeValue](XMLNode.nodeValue.md) · [XMLNode.toString](XMLNode.toString.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#createTextNode%28%29)
