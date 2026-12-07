# NetStream.send

[Русский](../ru/NetStream.send.md)

Publish a named AMF0 data message on an active RTMP publication. This can carry a marker alongside audio or video.

## Syntax

```actionscript
send(handlerName:String, [...optionalArgs]):Void
```

## Parameters

- `handlerName` — Message name interpreted by the receiving application.
- `optionalArgs` — Optional AMF0-compatible positional values.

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
        outgoing.onStatus = function(report) { if (!report.code.indexOf("NetStream.Publish.Start")) { outgoing.send("ready", "demo"); } };
        outgoing.publish("demo", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

## See also

[NetStream](NetStream.md) · [NetStream.publish](NetStream.publish.md) · [NetConnection.call](NetConnection.call.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_STREAM.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html#send%28%29)
