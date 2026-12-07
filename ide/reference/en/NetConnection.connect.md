# NetConnection.connect

[Русский](../ru/NetConnection.connect.md)

Select a local, HTTP gateway or RTMP application endpoint. On RTMP, wait for the connection-success status before using the stream.

## Syntax

```actionscript
connect(targetURI:String):Boolean
```

## Parameters

- `targetURI` — Null selects local playback. Use an absolute gateway URI for AMF0 HTTP or an approved RTMP application URI for persistent transport.

## Result and behavior

Returns whether the selected mode was accepted. HTTP remoting registers a gateway for separate requests, so isConnected stays false.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM provides local playback, AMF0 HTTP/HTTPS and persistent RTMP modes when their providers are present. Paired playback uses the services supplied by its host.

## Example

```actionscript
var connection = new NetConnection();
connection.onStatus = function(info) { trace(info.code); };
trace(connection.connect(null));
```

## See also

[NetConnection](NetConnection.md) · [NetConnection.isConnected](NetConnection.isConnected.md) · [NetConnection.uri](NetConnection.uri.md) · [NetStream.play](NetStream.play.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_REMOTING.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#connect%28%29)
