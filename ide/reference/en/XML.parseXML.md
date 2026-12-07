# XML.parseXML

[Русский](../ru/XML.parseXML.md)

Replace the tree with parsed XML. Check status after parsing before consuming the new tree.

## Syntax

```actionscript
parseXML(value:String):Void
```

## Parameters

- `value` — Source XML text. A new parse replaces the previous children.

## Result and behavior

Status is zero on success or negative on malformed input or resource-limit failure. Whitespace-only nodes are dropped when ignoreWhite is true.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML();
document.ignoreWhite = true;
document.parseXML("<list> <item>Tea</item> </list>");
trace(document.status); // 0
```

## See also

[XML](XML.md) · [XML.createElement](XML.createElement.md) · [XML.load](XML.load.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#parseXML%28%29)
