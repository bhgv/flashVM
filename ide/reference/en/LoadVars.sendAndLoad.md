# LoadVars.sendAndLoad

[Русский](../ru/LoadVars.sendAndLoad.md)

Send the encoded form to an endpoint and deliver its response to a separate LoadVars or XML object.

## Syntax

```actionscript
sendAndLoad(url:String, target:Object, [method:String]):Boolean
```

## Parameters

- `url` — Address resolved against the calling movie. Its host enforces the resource and origin policy.
- `target` — Object receiving the response and its load callbacks.
- `method` — GET adds encoded form fields to the query. POST sends a body and is the default.

## Result and behavior

A true value indicates queue acceptance. HTTP status and parsed data arrive on the recipient.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

Serve the SWF with a permitted endpoint named submit in the same directory. Return URL-encoded fields for LoadVars or well-formed XML for an XML recipient.

```actionscript
var form = new LoadVars();
form.item = "coffee";
var reply = new LoadVars();
reply.onLoad = function(ok) { if (ok) { trace(reply.accepted); } };
form.sendAndLoad("submit", reply);
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.addRequestHeader](LoadVars.addRequestHeader.md) · [LoadVars.load](LoadVars.load.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#sendAndLoad%28%29)
