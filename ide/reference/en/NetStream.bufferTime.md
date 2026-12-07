# NetStream.bufferTime

[Русский](../ru/NetStream.bufferTime.md)

Read the requested playback buffer lead in seconds. The initial setting is 0.1 seconds.

## Syntax

```actionscript
bufferTime:Number
```

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports FLV playback in SWF 7–8. Persistent RTMP and capture publication require the host's session provider and application grant.

## Example

Place a ScreenVideo FLV named demo.flv next to the SWF and enable the resource-load provider. Add a Video named screen when the sample displays pixels.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { trace(stream.bufferTime); };
stream.play("demo.flv");
```

## See also

[NetStream](NetStream.md) · [NetStream.setBufferTime](NetStream.setBufferTime.md) · [NetStream.bufferLength](NetStream.bufferLength.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#bufferTime)
