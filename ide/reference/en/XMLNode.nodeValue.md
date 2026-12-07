# XMLNode.nodeValue

[Русский](../ru/XMLNode.nodeValue.md)

Read or modify the literal text stored by a text node. For an element, inspect its children for text.

## Syntax

```actionscript
nodeValue:String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
item.firstChild.nodeValue = "Oolong";
trace(item.firstChild.nodeValue); // Oolong
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.nodeType](XMLNode.nodeType.md) · [XML.createTextNode](XML.createTextNode.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#nodeValue)
