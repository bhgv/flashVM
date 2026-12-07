# XMLNode.localName

[Русский](../ru/XMLNode.localName.md)

Read the qualified name after the colon. For an unprefixed element this is its full node name.

## Syntax

```actionscript
localName:String
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM exposes namespace queries and qualified-name properties in SWF 8. They operate on the parsed tree without I/O.

## Example

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.localName); // entry
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.nodeName](XMLNode.nodeName.md) · [XMLNode.prefix](XMLNode.prefix.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#localName)
