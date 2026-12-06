# Channel.waitDirections

[Русский](../../ru/types/Channel.waitDirections.md)

Read the current state of directions with active waiters on a local in-process channel.

## Syntax

```actionscript
port.waitDirections():Number
```

## Result and errors

Returns a bit mask. Bit `1` means send waiters, bit `2` means receive waiters and `3` means both. A zero value means neither. The snapshot does not wait for a peer or reserve a message. File and remote channels reject this query.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

A new queue with no waiters prints `0`.

```actionscript
var port = channel.create(1);
trace(port.waitDirections());
port.close();
```

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/include/flashvm/channel.h)
