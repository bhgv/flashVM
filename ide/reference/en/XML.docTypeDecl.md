# XML.docTypeDecl

[Русский](../ru/XML.docTypeDecl.md)

Read or set the document type declaration. FlashVM preserves this markup while handling its parser limits independently.

## Syntax

```actionscript
docTypeDecl:String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supplies the XML parser and tree in SWF 5–8. The same parser is present with and without DisVM.

## Example

```actionscript
var document = new XML();
document.parseXML("<!DOCTYPE root><root/>");
trace(document.docTypeDecl);
```

## See also

[XML](XML.md) · [XML.xmlDecl](XML.xmlDecl.md) · [XML.parseXML](XML.parseXML.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#docTypeDecl)
