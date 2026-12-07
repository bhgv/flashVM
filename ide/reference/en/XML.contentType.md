# XML.contentType

[Русский](../ru/XML.contentType.md)

Select the outgoing media type for XML data requests. The header describes the serialized XML body.

## Syntax

```actionscript
contentType:String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supplies the XML parser and tree in SWF 5–8. The same parser is present with and without DisVM.

## Example

```actionscript
var document = new XML();
document.contentType = "text/xml";
trace(document.contentType); // text/xml
```

## See also

[XML](XML.md) · [XML.sendAndLoad](XML.sendAndLoad.md) · [XML.addRequestHeader](XML.addRequestHeader.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#contentType)
