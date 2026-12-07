# XML.load

[Русский](../ru/XML.load.md)

Queue acquisition of a document or form. Attach the completion callback first to observe parsed values or failure.

## Syntax

```actionscript
load(url:String):Boolean
```

## Parameters

- `url` — Address resolved against the calling movie. Its host enforces the resource and origin policy.

## Result and behavior

Returns true if queued. onLoad reports the eventual result. Overriding onData gives the handler responsibility for processing the raw response.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

Put catalog.xml beside the movie, for example a document with a catalog root element, and enable resource loading.

```actionscript
var document = new XML();
document.onLoad = function(ok) { if (ok) { trace(document.firstChild.nodeName); } };
trace(document.load("catalog.xml"));
```

## See also

[XML](XML.md) · [XML.getBytesLoaded](XML.getBytesLoaded.md) · [XML.getBytesTotal](XML.getBytesTotal.md) · [XML.sendAndLoad](XML.sendAndLoad.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#load%28%29)
