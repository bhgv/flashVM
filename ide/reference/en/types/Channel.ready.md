# Channel.ready

[Русский](../../ru/types/Channel.ready.md)

Check whether a memory channel can supply one message now.

## Syntax

```actionscript
port.ready():Boolean
```

## Result and errors

Returns a readiness snapshot, with no dequeue or reservation. Another receiver can consume the message before you call [recv](Channel.recv.md). On a file adapter it checks for remaining bytes, with record validation deferred to receive.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

With one participant the queue reports `true` before receiving the value.

```actionscript
var port = channel.create(1);
port.send(42);
trace(port.ready());
port.close();
```

[Channel.recv](Channel.recv.md) · [Channel.pending](Channel.pending.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
