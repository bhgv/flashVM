# NetStream.publish

[Русский](../ru/NetStream.publish.md)

Open RTMP publication on an established connection. Wait for NetStream.Publish.Start before sending data.

## Syntax

```actionscript
publish(name:Object, [type:String]):Void
```

## Parameters

- `name` — Single stream name. Pass false to retire an active publication while keeping the connection.
- `type` — Optional server mode live, record or append. Defaults to live. Recording behavior belongs to the server.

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
        outgoing.onStatus = function(info) { trace(info.code); };
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## See also

[NetStream](NetStream.md) · [NetStream.send](NetStream.send.md) · [NetStream.close](NetStream.close.md) · [NetStream.attachVideo](NetStream.attachVideo.md) · [NetStream.attachAudio](NetStream.attachAudio.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#publish%28%29)
