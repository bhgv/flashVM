# XML

[Русский](../ru/XML.md)

Read, edit and serialize a document tree. Use XMLNode properties to walk elements, text and siblings.

## Syntax

```actionscript
XML([text:String])
```

## Parameters

- `text` — Optional XML text. Omitting it starts with an empty document.

## Result and behavior

Input is limited to 1 MiB and 128 levels by the FlashVM parser. External DTDs or custom entities require other tooling.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
trace(document.firstChild.nodeName); // list
```

## See also

[XML.parseXML](XML.parseXML.md) · [XMLNode](XMLNode.md) · [XML.createElement](XML.createElement.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html)
