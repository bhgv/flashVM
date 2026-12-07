# NetStream.attachAudio

[Русский](../ru/NetStream.attachAudio.md)

Choose the granted Microphone for RTMP publication. Attach it before publishing. Null releases audio and drops its pending transport data.

## Syntax

```actionscript
attachAudio(theMicrophone:Microphone):Void
```

## Parameters

- `theMicrophone` — Granted Microphone from this context, or null to detach it.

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
        outgoing.attachAudio(Microphone.get());
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## See also

[NetStream](NetStream.md) · [Microphone.get](Microphone.get.md) · [NetStream.publish](NetStream.publish.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#attachAudio%28%29)
