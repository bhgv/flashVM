# flash.external.ExternalInterface.available

[Русский](../ru/flash.external.ExternalInterface.available.md)

Check whether a SWF 8 movie has a container callback.

## Syntax

```actionscript
flash.external.ExternalInterface.available:Boolean
```

## Contract

Read true to know that the FlashVM embedding registered its host service for this source version. The host can still reject a specific [call](flash.external.ExternalInterface.call.md). DisVM is optional.

## Availability

Flash Player 8 · FlashVM with an explicit host callback

## Example

```actionscript
var bridge = flash.external.ExternalInterface;
trace(bridge.available);
```

[Provider guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md)
