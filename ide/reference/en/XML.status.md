# XML.status

[Русский](../ru/XML.status.md)

Read the XML parse result. Zero indicates success. A negative value denotes malformed input or a parser limit.

## Syntax

```actionscript
status:Number
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supplies the XML parser and tree in SWF 5–8. The same parser is present with and without DisVM.

## Example

```actionscript
var document = new XML();
document.parseXML("<root/>");
trace(document.status); // 0
```

## See also

[XML](XML.md) · [XML.parseXML](XML.parseXML.md) · [XML.loaded](XML.loaded.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#status)
