# XML.loaded

[Русский](../ru/XML.loaded.md)

Read the state of the most recent data request delivered to this XML target. Use onLoad for completion.

## Syntax

```actionscript
loaded:Boolean
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supplies the XML parser and tree in SWF 5–8. The same parser is present with and without DisVM.

## Example

Run with a host data provider and a valid catalog.xml.

```actionscript
var document = new XML();
document.onLoad = function(ok) { trace(document.loaded); };
document.load("catalog.xml");
```

## See also

[XML](XML.md) · [XML.load](XML.load.md) · [XML.status](XML.status.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#loaded)
