# NetConnection.isConnected

[Русский](../ru/NetConnection.isConnected.md)

Read whether the connection is local and open or an RTMP session is established. An HTTP gateway registration leaves this value false.

## Syntax

```actionscript
isConnected:Boolean
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM provides local playback, AMF0 HTTP/HTTPS and persistent RTMP modes when their providers are present. Paired playback uses the services supplied by its host.

## Example

```actionscript
var connection = new NetConnection();
connection.connect(null);
trace(connection.isConnected); // true
```

## See also

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [NetConnection.uri](NetConnection.uri.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_REMOTING.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#isConnected)
