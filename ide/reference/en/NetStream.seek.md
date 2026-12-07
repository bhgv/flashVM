# NetStream.seek

[Русский](../ru/NetStream.seek.md)

Queue a new playback position at the preceding video keyframe. The request also works while paused.

## Syntax

```actionscript
seek(offset:Number):Void
```

## Parameters

- `offset` — Requested playback time in seconds.

## Result and behavior

SWF 8 emits NetStream.Seek.Notify before position and picture commit. SWF 7 applies a successful seek silently. Invalid positions can report NetStream.Seek.InvalidTime.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports FLV playback in SWF 7–8. Persistent RTMP and capture publication require the host's session provider and application grant.

## Example

Place a ScreenVideo FLV named demo.flv next to the SWF and enable the resource-load provider. Add a Video named screen when the sample displays pixels.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { if (!info.code.indexOf("NetStream.Play.Start")) { stream.seek(2); } };
stream.play("demo.flv");
```

## See also

[NetStream](NetStream.md) · [NetStream.time](NetStream.time.md) · [NetStream.pause](NetStream.pause.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#seek%28%29)
