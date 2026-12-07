# flash.external.ExternalInterface

[Русский](../ru/flash.external.ExternalInterface.md)

Use this static object to exchange named calls with the SWF container. Check available, then call a container operation or publish a callback that the container can invoke.

## Syntax

```actionscript
flash.external.ExternalInterface
```

## Availability

- Classic Flash Player 8 in the AVM1 reference range.
- FlashVM supports its registered container bridge in SWF 8. Both players need an embedder which supplies that binding. DisVM alone supplies no browser bridge.

## Example

```actionscript
var bridge = flash.external.ExternalInterface;
trace(bridge.available);
```

## See also

[flash.external.ExternalInterface.available](flash.external.ExternalInterface.available.md) · [flash.external.ExternalInterface.call](flash.external.ExternalInterface.call.md) · [flash.external.ExternalInterface.addCallback](flash.external.ExternalInterface.addCallback.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/external/ExternalInterface.html)
