# System

[Русский](../ru/System.md)

Group playback and security settings in a global object. FlashVM exposes XMLSocket policy registration through System.security.loadPolicyFile. Check for individual members before using APIs from the classic player.

## Syntax

```actionscript
System
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes loadPolicyFile in SWF 7 and 8. It needs a policy source registered by the embedding host. The paired player uses the same policy implementation.

## Example

```actionscript
var security = System.security;
if (security.loadPolicyFile) {
    trace("XMLSocket policy API available");
}
```

## See also

[XMLSocket](../../../flashVM/doc/AVM1_CONNECTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/System.html)
