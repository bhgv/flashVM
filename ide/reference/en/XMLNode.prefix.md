# XMLNode.prefix

[Русский](../ru/XMLNode.prefix.md)

Read the part of the node name before the colon. Use it when following an in-scope xmlns declaration.

## Syntax

```actionscript
prefix:String
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes namespace queries and qualified-name properties in SWF 8. They operate on the parsed tree without I/O.

## Example

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.prefix); // item
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.localName](XMLNode.localName.md) · [XMLNode.getNamespaceForPrefix](XMLNode.getNamespaceForPrefix.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#prefix)
