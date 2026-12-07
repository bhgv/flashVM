# System.security

[Русский](../ru/System.security.md)

Access the XMLSocket policy registration supplied by FlashVM for the calling movie.

## Syntax

```actionscript
System.security
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM provides this XMLSocket policy API in SWF 7–8. The effect requires a network-enabled build and a supported HTTP(S) source context.

## Example

```actionscript
var security = System.security;
trace(security.loadPolicyFile);
```

## See also

[System](System.md) · [System.security.loadPolicyFile](System.security.loadPolicyFile.md) · [XMLSocket.connect](XMLSocket.connect.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/System/security.html)
