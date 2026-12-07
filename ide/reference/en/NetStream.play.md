# NetStream.play

[Русский](../ru/NetStream.play.md)

Start or replace an acquisition. Local connections queue an FLV URL. With an admitted RTMP session the name selects a server-side stream.

## Syntax

```actionscript
play(name:Object, [start:Number], [len:Number], [reset:Object]):Void
```

## Parameters

- `name` — FLV URL for local mode or a single stream name for RTMP.
- `start` — Classic Flash start option. FlashVM uses the one-argument play form.
- `len` — Classic Flash duration option. Use seek or close in the FlashVM playback profile.
- `reset` — Classic Flash playlist/reset selection. FlashVM replaces the preceding request.

## Result and behavior

Watch onStatus for Play.Start, Play.StreamNotFound and Play.Failed. A queued request alone gives no playback guarantee.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports FLV playback in SWF 7–8. Persistent RTMP and capture publication require the host's session provider and application grant.

## Example

Place a ScreenVideo FLV named demo.flv next to the SWF and enable the resource-load provider. Add a Video named screen when the sample displays pixels.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
stream.onStatus = function(info) { trace(info.code); };
screen.attachVideo(stream);
stream.play("demo.flv");
```

## See also

[NetStream](NetStream.md) · [NetStream.seek](NetStream.seek.md) · [Video.attachVideo](Video.attachVideo.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#play%28%29)
