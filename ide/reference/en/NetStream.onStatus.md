# NetStream.onStatus

[Русский](../ru/NetStream.onStatus.md)

Observe status notices from playback, seek, buffering or publication.

## Syntax

```actionscript
onStatus:Function
```

## Parameters

- `callback argument` — Status object with code and level. Some status codes also carry details.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM delivers the callback on the movie owner when the corresponding media provider is active.

## Example

Use SWF 7 or 8 with a local FLV called demo.flv.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { trace(info.code); };
stream.play("demo.flv");
```

## See also

[NetStream.play](NetStream.play.md) · [NetStream.seek](NetStream.seek.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#onStatus)
