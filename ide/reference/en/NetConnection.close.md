# NetConnection.close

[Русский](../ru/NetConnection.close.md)

Close the selected connection and fence pending work for it. A persistent RTMP application and its bound streams are released.

## Syntax

```actionscript
close():Void
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM provides local playback, AMF0 HTTP/HTTPS and persistent RTMP modes when their providers are present. Paired playback uses the services supplied by its host.

## Example

```actionscript
var connection = new NetConnection();
connection.connect(null);
connection.close();
trace(connection.isConnected); // false
```

## See also

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [NetStream.close](NetStream.close.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_NET_REMOTING.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#close%28%29)
