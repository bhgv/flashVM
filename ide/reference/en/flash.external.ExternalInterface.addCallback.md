# flash.external.ExternalInterface.addCallback

[Русский](../ru/flash.external.ExternalInterface.addCallback.md)

Register one callable ActionScript function under a name selected for the host interface.

## Syntax

```actionscript
flash.external.ExternalInterface.addCallback(name:String, receiver:Object, method:Function):Boolean
```

## Contract

Pass a nonempty export name, the receiver to use as this (or null), and the function to invoke. The host authorizes the name. On success the method returns true and the context retains the receiver and function until replacement or removal of the host binding.

## Availability

Flash Player 8 · FlashVM with an authorizing host callback

## Example

```actionscript
function currentPage() {
    return "Settings";
}
var bridge = flash.external.ExternalInterface;
trace(bridge.addCallback("currentPage", null, currentPage));
```

[Provider guide](../../../flashVM/doc/AVM1_HOST_SERVICES.md)
