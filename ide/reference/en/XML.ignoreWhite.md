# XML.ignoreWhite

[Русский](../ru/XML.ignoreWhite.md)

Choose whether subsequent parses skip whitespace-only text nodes. The FlashVM default preserves them.

## Syntax

```actionscript
ignoreWhite:Boolean
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supplies the XML parser and tree in SWF 5–8. The same parser is present with and without DisVM.

## Example

```actionscript
var document = new XML();
document.ignoreWhite = true;
document.parseXML("<root> <a/> </root>");
trace(document.firstChild.childNodes.length); // 1
```

## See also

[XML](XML.md) · [XML.parseXML](XML.parseXML.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#ignoreWhite)
