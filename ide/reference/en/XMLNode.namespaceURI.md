# XMLNode.namespaceURI

[Русский](../ru/XMLNode.namespaceURI.md)

Resolve the URI of the namespace associated with this element's qualified name. Ancestor declarations participate.

## Syntax

```actionscript
namespaceURI:String
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes namespace queries and qualified-name properties in SWF 8. They operate on the parsed tree without I/O.

## Example

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.namespaceURI); // urn:items
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.prefix](XMLNode.prefix.md) · [XMLNode.getNamespaceForPrefix](XMLNode.getNamespaceForPrefix.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#namespaceURI)
