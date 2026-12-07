# XMLNode.getNamespaceForPrefix

[Русский](../ru/XMLNode.getNamespaceForPrefix.md)

Resolve an in-scope namespace prefix by inspecting the element and its ancestors. Nearer declarations take precedence.

## Syntax

```actionscript
getNamespaceForPrefix(prefix:String):String
```

## Parameters

- `prefix` — Name before the colon. Use an empty string for the default namespace.

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes namespace queries and qualified-name properties in SWF 8. They operate on the parsed tree without I/O.

## Example

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.getNamespaceForPrefix("item")); // urn:items
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.namespaceURI](XMLNode.namespaceURI.md) · [XMLNode.getPrefixForNamespace](XMLNode.getPrefixForNamespace.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#getNamespaceForPrefix%28%29)
