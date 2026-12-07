# XMLNode.cloneNode

[Русский](../ru/XMLNode.cloneNode.md)

Create a detached copy. With a deep copy the descendants also receive separate identities.

## Syntax

```actionscript
cloneNode(deep:Boolean):XMLNode
```

## Parameters

- `deep` — True copies descendants. False copies just the selected node and its own attributes.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
var copy = item.cloneNode(true);
trace(copy.firstChild.nodeValue); // Tea
```

## See also

[XMLNode](XMLNode.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#cloneNode%28%29)
