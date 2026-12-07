# XMLNode.attributes

[Русский](../ru/XMLNode.attributes.md)

Read or edit the attribute object of an element. Named members represent attribute names and hold their values.

## Syntax

```actionscript
attributes:Object
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supplies the XML parser and tree in SWF 5–8. The same parser is present with and without DisVM.

## Example

```actionscript
var xml = new XML("<root/>");
var root = xml.firstChild;
root.attributes.role = "example";
trace(root.attributes.role); // example
```

## See also

[XMLNode.nodeName](XMLNode.nodeName.md) · [XMLNode.toString](XMLNode.toString.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#attributes)
