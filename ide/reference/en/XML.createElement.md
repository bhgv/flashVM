# XML.createElement

[Русский](../ru/XML.createElement.md)

Create a detached element node. Append it to a parent to publish it in that document.

## Syntax

```actionscript
createElement(name:String):XMLNode
```

## Parameters

- `name` — Element's qualified name, for example item or ns:item.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML();
var item = document.createElement("item");
document.appendChild(item);
trace(document.toString());
```

## See also

[XML](XML.md) · [XML.createTextNode](XML.createTextNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#createElement%28%29)
