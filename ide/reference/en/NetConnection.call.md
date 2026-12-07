# NetConnection.call

[Русский](../ru/NetConnection.call.md)

Queue an AMF0 command. HTTP uses an envelope sent to the configured gateway. Persistent RTMP sends an application call.

## Syntax

```actionscript
call(remoteMethod:String, resultObject:Object, [...arguments]):Void
```

## Parameters

- `remoteMethod` — The endpoint's command name.
- `resultObject` — Responder with onResult and onStatus, or null for a call without callbacks.
- `arguments` — Optional AMF0-compatible positional values snapshotted for the request.

## Result and behavior

Reply delivery runs on the movie owner. Replacing or closing the connection discards queued and late replies for the old endpoint.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM provides local playback, AMF0 HTTP/HTTPS and persistent RTMP modes when their providers are present. Paired playback uses the services supplied by its host.

## Example

Use a local AMF0 fixture that exposes Example.echo and grants this movie access to its gateway.

```actionscript
var connection = new NetConnection();
connection.connect("http://127.0.0.1:8080/gateway");
var responder = new Object();
responder.onResult = function(value) { trace(value); };
responder.onStatus = function(error) { trace(error); };
connection.call("Example.echo", responder, "hello");
```

## See also

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [NetConnection.close](NetConnection.close.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_REMOTING.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#call%28%29)
