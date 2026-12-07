# XMLSocket.connect

[Русский](../ru/XMLSocket.connect.md)

Request a socket connection. A new accepted request replaces the previous attempt. Use onConnect to observe actual success.

## Syntax

```actionscript
connect(host:String, port:Number):Boolean
```

## Parameters

- `host` — Destination hostname, or null to use the movie host.
- `port` — TCP port. FlashVM rejects ports below 1024 before running policy.

## Result and behavior

True indicates initiation. A permission denial or connection failure can still be reported later.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this namespace in SWF 5–8 in builds with OS_PORTS. Destination admission and connection lifetime belong to the host.

## Example

Use a test server on port 1801 that exchanges NUL-terminated records. Let the host authorize it for the movie. Null resolves to the movie's source host.

```actionscript
var socket = new XMLSocket();
socket.onConnect = function(ok) { trace(ok); };
trace(socket.connect(null, 1801));
```

## See also

[XMLSocket](XMLSocket.md) · [XMLSocket.send](XMLSocket.send.md) · [XMLSocket.close](XMLSocket.close.md) · [System](System.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html#connect%28%29)
