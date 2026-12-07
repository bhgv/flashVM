# LoadVars.load

[Русский](../ru/LoadVars.load.md)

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

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

Put message.txt beside the movie with URL-encoded fields, such as message=Hello+world, and enable resource loading.

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { if (ok) { trace(form.message); } };
trace(form.load("message.txt"));
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.getBytesLoaded](LoadVars.getBytesLoaded.md) · [LoadVars.getBytesTotal](LoadVars.getBytesTotal.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#load%28%29)
