# XML.sendAndLoad

[Русский](../ru/XML.sendAndLoad.md)

Serialize this XML document into a request and deliver the response to the supplied XML object.

## Syntax

```actionscript
sendAndLoad(url:String, resultXML:XML, [method:String]):Boolean
```

## Parameters

- `url` — Address resolved against the calling movie. Its host enforces the resource and origin policy.
- `resultXML` — Object receiving the response and its load callbacks.
- `method` — Classic method selector. The FlashVM XML data profile posts serialized XML.

## Result and behavior

A true value indicates queue acceptance. HTTP status and parsed data arrive on the recipient.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM exposes XML and XMLNode from SWF 5. Parsing and editing run locally in both players. External loading requires a host data provider.

## Example

Serve the SWF with a permitted endpoint named submit in the same directory. Return URL-encoded fields for LoadVars or well-formed XML for an XML recipient.

```actionscript
var document = new XML("<message>Ready</message>");
var reply = new XML();
reply.onLoad = function(ok) { if (ok) { trace(reply.firstChild.nodeName); } };
document.sendAndLoad("submit", reply);
```

## See also

[XML](XML.md) · [XML.addRequestHeader](XML.addRequestHeader.md) · [XML.load](XML.load.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#sendAndLoad%28%29)
