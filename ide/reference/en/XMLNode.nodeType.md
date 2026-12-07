# XMLNode.nodeType

[Русский](../ru/XMLNode.nodeType.md)

Read the numeric kind. Element nodes use 1 and text nodes use 3.

## Syntax

```actionscript
nodeType:Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.nodeType); // 1
trace(item.firstChild.nodeType); // 3
```

## See also

[XMLNode](XMLNode.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#nodeType)
