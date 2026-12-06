# Channel.waitingRecvs

[Русский](../../ru/types/Channel.waitingRecvs.md)

Read the current state of threads waiting for incoming data or resumed delivery on a local in-process channel.

## Syntax

```actionscript
port.waitingRecvs():Number
```

## Result and errors

Returns the number of waiting receivers. The snapshot does not wait for a peer or reserve a message. File and remote channels reject this query.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

A new queue with no waiters prints `0`.

```actionscript
var port = channel.create(1);
trace(port.waitingRecvs());
port.close();
```

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/include/flashvm/channel.h)
