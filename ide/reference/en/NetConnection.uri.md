# NetConnection.uri

[Русский](../ru/NetConnection.uri.md)

Read the endpoint URI recorded for the connection. For a local connection the value is null.

## Syntax

```actionscript
uri:String
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM provides local playback, AMF0 HTTP/HTTPS and persistent RTMP modes when their providers are present. Paired playback uses the services supplied by its host.

## Example

```actionscript
var connection = new NetConnection();
connection.connect(null);
trace(connection.uri); // null
```

## See also

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_REMOTING.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#uri)
