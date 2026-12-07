# XMLSocket

[Русский](../ru/XMLSocket.md)

Exchange NUL-terminated text messages over a TCP connection. The default receive handler parses a complete message into an XML object for onXML.

## Syntax

```actionscript
XMLSocket()
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this namespace in SWF 5–8 in builds with OS_PORTS. Destination admission and connection lifetime belong to the host.

## Example

Use a test server on port 1801 that exchanges NUL-terminated records. Let the host authorize it for the movie. Null resolves to the movie's source host.

```actionscript
var socket = new XMLSocket();
socket.onXML = function(message) { trace(message.firstChild.nodeName); };
socket.connect(null, 1801);
```

## See also

[XMLSocket.connect](XMLSocket.connect.md) · [XMLSocket.send](XMLSocket.send.md) · [XMLSocket.close](XMLSocket.close.md) · [XML](XML.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html)
