# XML.xmlDecl

[Русский](../ru/XML.xmlDecl.md)

Read the XML declaration preserved from parsing, or set it before serialization.

## Syntax

```actionscript
xmlDecl:String
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supplies the XML parser and tree in SWF 5–8. The same parser is present with and without DisVM.

## Example

```actionscript
var document = new XML();
document.parseXML("<?xml version='1.0'?><root/>");
trace(document.xmlDecl);
```

## See also

[XML](XML.md) · [XML.docTypeDecl](XML.docTypeDecl.md) · [XMLNode.toString](XMLNode.toString.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#xmlDecl)
