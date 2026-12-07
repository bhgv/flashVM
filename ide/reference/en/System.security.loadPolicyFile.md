# System.security.loadPolicyFile

[Русский](../ru/System.security.loadPolicyFile.md)

Register a supplemental XMLSocket policy endpoint. The worker reads it later if a corresponding cross-host connection needs authorization.

## Syntax

```actionscript
loadPolicyFile(url:String):Void
```

## Parameters

- `url` — xmlsocket:// address of a policy service on the destination hostname. Its port may differ from the application port.

## Result and behavior

Stores the endpoint for the scope of the calling movie. Host override or master policy can determine whether a later probe is needed.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM provides this XMLSocket policy API in SWF 7–8. The effect requires a network-enabled build and a supported HTTP(S) source context.

## Example

Replace the sample hostname with your authorized policy and application host. The server policy must admit the movie's origin and the application port.

```actionscript
System.security.loadPolicyFile("xmlsocket://messages.example.test:1800");
var socket = new XMLSocket();
socket.onConnect = function(ok) { trace(ok); };
socket.connect("messages.example.test", 1801);
```

## See also

[System.security](System.security.md) · [XMLSocket.connect](XMLSocket.connect.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/System/security.html#loadPolicyFile%28%29)
