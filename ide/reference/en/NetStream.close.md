# NetStream.close

[Русский](../ru/NetStream.close.md)

Release stream acquisition and decoder state or retire the RTMP stream ID. The NetConnection can remain open.

## Syntax

```actionscript
close():Void
```

## Result and behavior

Late responses are fenced. Use Video.clear to remove a retained picture.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports FLV playback in SWF 7–8. Persistent RTMP and capture publication require the host's session provider and application grant.

## Example

Place a ScreenVideo FLV named demo.flv next to the SWF and enable the resource-load provider. Add a Video named screen when the sample displays pixels.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.play("demo.flv");
stream.close();
```

## See also

[NetStream](NetStream.md) · [NetConnection.close](NetConnection.close.md) · [Video.clear](Video.clear.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#close%28%29)
