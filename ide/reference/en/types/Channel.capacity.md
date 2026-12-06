# Channel.capacity

[Русский](../../ru/types/Channel.capacity.md)

Change the maximum queued message count of a memory channel.

## Syntax

```actionscript
port.capacity(limit:Number):Void
```

## Parameters

- `limit` — Nonnegative integer of native queue-size range. Use zero for an unbounded queue.

## Result and errors

Returns `undefined`. Already accepted messages stay queued when the capacity decreases. An increase can wake senders waiting for space. File channels reject this operation.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The second send fits after expanding the queue. The result is `42`.

```actionscript
var port = channel.create(1);
port.send(20);
port.capacity(2);
port.send(22);
trace(port.recv() + port.recv());
port.close();
```

[Channel.pending](Channel.pending.md) · [Channel.send](Channel.send.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
