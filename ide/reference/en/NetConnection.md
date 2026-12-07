# NetConnection

[Русский](../ru/NetConnection.md)

Choose the transport for a NetStream or a remote AMF0 service. A null connection supplies local FLV acquisition.

## Syntax

```actionscript
NetConnection()
```

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM provides local playback, AMF0 HTTP/HTTPS and persistent RTMP modes when their providers are present. Paired playback uses the services supplied by its host.

## Example

```actionscript
var connection = new NetConnection();
connection.connect(null);
trace(connection.isConnected);
```

## See also

[NetConnection.connect](NetConnection.connect.md) · [NetConnection.call](NetConnection.call.md) · [NetStream](NetStream.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_REMOTING.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html)
