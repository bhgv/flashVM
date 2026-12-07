# NetStream.attachVideo

[Русский](../ru/NetStream.attachVideo.md)

Choose a granted Camera for RTMP publication. For on-stage playback, call attachVideo on the Video surface with the receiving stream.

## Syntax

```actionscript
attachVideo(theCamera:Camera, [snapshotMilliseconds:Number]):Void
```

## Parameters

- `theCamera` — Granted Camera in this context or null to detach.
- `snapshotMilliseconds` — Classic Flash snapshot interval in milliseconds. FlashVM currently uses live camera delivery.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM supports FLV playback in SWF 7–8. Persistent RTMP and capture publication require the host's session provider and application grant.

## Example

Run SWF 8 with an authorized local RTMP application, a live session provider and a device grant if attaching capture. Replace the loopback address with your application URL.

```actionscript
var connection = new NetConnection();
var outgoing = null;
connection.onStatus = function(info) {
    if (!info.code.indexOf("NetConnection.Connect.Success")) {
        outgoing = new NetStream(connection);
        outgoing.attachVideo(Camera.get());
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## See also

[NetStream](NetStream.md) · [Camera.get](Camera.get.md) · [NetStream.publish](NetStream.publish.md) · [Video.attachVideo](Video.attachVideo.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#attachVideo%28%29)
