# Channel.waitingSenders

[Русский](../../ru/types/Channel.waitingSenders.md)

Read the current state of threads waiting for space or receipt on a local in-process channel.

## Syntax

```actionscript
port.waitingSenders():Number
```

## Result and errors

Returns the number of waiting senders. The snapshot does not wait for a peer or reserve a message. File and remote channels reject this query.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

A new queue with no waiters prints `0`.

```actionscript
var port = channel.create(1);
trace(port.waitingSenders());
port.close();
```

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/include/flashvm/channel.h)
