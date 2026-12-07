# NetStream.bytesTotal

[Русский](../ru/NetStream.bytesTotal.md)

Read the final resource size in bytes when reported by the provider. Before the total is known it can be zero.

## Syntax

```actionscript
bytesTotal:Number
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
stream.onStatus = function(info) { trace(stream.bytesTotal); };
stream.play("demo.flv");
```

## See also

[NetStream](NetStream.md) · [NetStream.bytesLoaded](NetStream.bytesLoaded.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#bytesTotal)
