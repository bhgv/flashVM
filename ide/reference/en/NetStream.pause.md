# NetStream.pause

[Русский](../ru/NetStream.pause.md)

Pause or resume the active playhead. Omitting the flag toggles state. The visible frame can remain on the Video during pause.

## Syntax

```actionscript
pause([flag:Boolean]):Void
```

## Parameters

- `flag` — True pauses, false resumes, omission toggles.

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
stream.pause(true);
stream.pause(false);
```

## See also

[NetStream](NetStream.md) · [NetStream.time](NetStream.time.md) · [NetStream.seek](NetStream.seek.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#pause%28%29)
