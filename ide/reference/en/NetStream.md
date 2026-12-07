# NetStream

[Русский](../ru/NetStream.md)

Keep media playback or publication state on a NetConnection. Attach a stream to an authored Video for visible output.

## Syntax

```actionscript
NetStream(connection:NetConnection)
```

## Parameters

- `connection` — Same-context NetConnection. A local connection is used for FLV files, an accepted RTMP application for persistent playback or publication.

![FLV acquisition and picture delivery through NetConnection, NetStream and Video](../images/avm1-flv-route.svg)

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports FLV playback in SWF 7–8. Persistent RTMP and capture publication require the host's session provider and application grant.

## Example

Place a ScreenVideo FLV named demo.flv next to the SWF and enable the resource-load provider. Add a Video named screen when the sample displays pixels.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
screen.attachVideo(stream);
stream.play("demo.flv");
```

## See also

[NetConnection.connect](NetConnection.connect.md) · [NetStream.play](NetStream.play.md) · [NetStream.publish](NetStream.publish.md) · [Video.attachVideo](Video.attachVideo.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html)
