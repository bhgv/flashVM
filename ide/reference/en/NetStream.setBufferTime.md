# NetStream.setBufferTime

[Русский](../ru/NetStream.setBufferTime.md)

Set how much buffer lead should be present before starting or resuming progressive playback.

## Syntax

```actionscript
setBufferTime(bufferTime:Number):Void
```

## Parameters

- `bufferTime` — Requested lead in seconds. Defaults to 0.1 until changed.

## Result and behavior

An already complete response can play its available data immediately. Read bufferLength to observe the actual buffered duration.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports FLV playback in SWF 7–8. Persistent RTMP and capture publication require the host's session provider and application grant.

## Example

Place a ScreenVideo FLV named demo.flv next to the SWF and enable the resource-load provider. Add a Video named screen when the sample displays pixels.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.setBufferTime(1);
stream.play("demo.flv");
```

## See also

[NetStream](NetStream.md) · [NetStream.bufferTime](NetStream.bufferTime.md) · [NetStream.bufferLength](NetStream.bufferLength.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#setBufferTime%28%29)
