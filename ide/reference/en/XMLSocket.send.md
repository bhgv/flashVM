# XMLSocket.send

[Русский](../ru/XMLSocket.send.md)

Convert the value to text and queue one complete record with a trailing NUL. Send after onConnect reports success.

## Syntax

```actionscript
send(data:Object):Void
```

## Parameters

- `data` — Value converted to text for the receiver. Use complete XML when the peer expects parsed messages.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this namespace in SWF 5–8 in builds with OS_PORTS. Destination admission and connection lifetime belong to the host.

## Example

Use a test server on port 1801 that exchanges NUL-terminated records. Let the host authorize it for the movie. Null resolves to the movie's source host.

```actionscript
var socket = new XMLSocket();
socket.onConnect = function(ok) { if (ok) { socket.send("<hello/>"); } };
socket.connect(null, 1801);
```

## See also

[XMLSocket](XMLSocket.md) · [XMLSocket.connect](XMLSocket.connect.md) · [XMLSocket.close](XMLSocket.close.md) · [XMLNode.toString](XMLNode.toString.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html#send%28%29)
