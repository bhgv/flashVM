# flash.external.ExternalInterface.call

[Русский](../ru/flash.external.ExternalInterface.call.md)

Call an operation published by the SWF's containing application. In a classic browser player that operation can be a JavaScript function. In FlashVM it is a named callback selected by the embedder.

## Syntax

```actionscript
flash.external.ExternalInterface.call(methodName:String, ...arguments):Object
```

## Parameters

- `methodName` — Nonempty operation name. Use the spelling published by the container, for example `"hostTitle"`.
- `arguments` — Optional positional values. The native callback receives them in order, together with the source SWF URL. The callback decides which argument types it accepts.

## Result and errors

Returns the host's value. With no registered host, an unknown operation, or a request rejected as unsupported, FlashVM returns `null`. Other failures, such as a failure while converting the name to a string, propagate through the call. Check [available](flash.external.ExternalInterface.available.md) before calling. It indicates that a host is present, and individual calls can still be declined.

## Availability

- Classic Flash Player 8 for AVM1. Browser integration uses that player's embedding and permission rules.
- FlashVM uses the [explicit host binding](../../../flashVM/doc/AVM1_HOST_SERVICES.md) in a SWF 8 context. The standalone or paired player needs a host that installs this callback. DisVM does not supply a browser script bridge by itself.

## Example

Register a host operation called `hostTitle` that returns a string. This is the same setup described in the host-services guide.

```actionscript
var bridge = flash.external.ExternalInterface;
if (bridge.available) {
    var title = bridge.call("hostTitle");
    if (title != null) {
        trace(title);
    }
}
```

The title appears in Trace only when the host accepts the request.

[Publish a callback to the host](flash.external.ExternalInterface.addCallback.md) · [Container services](../../../flashVM/doc/AVM1_HOST_SERVICES.md)
