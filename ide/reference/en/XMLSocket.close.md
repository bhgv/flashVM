# XMLSocket.close

[Русский](../ru/XMLSocket.close.md)

Close the connection or cancel its pending attempt and discard queued events belonging to it.

## Syntax

```actionscript
close():Void
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this namespace in SWF 5–8 in builds with OS_PORTS. Destination admission and connection lifetime belong to the host.

## Example

Use a test server on port 1801 that exchanges NUL-terminated records. Let the host authorize it for the movie. Null resolves to the movie's source host.

```actionscript
var socket = new XMLSocket();
socket.connect(null, 1801);
socket.close();
```

## See also

[XMLSocket](XMLSocket.md) · [XMLSocket.connect](XMLSocket.connect.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html#close%28%29)
