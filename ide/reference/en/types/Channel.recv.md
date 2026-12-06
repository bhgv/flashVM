# Channel.recv

[Русский](../../ru/types/Channel.recv.md)

Remove the next value from a channel.

## Syntax

```actionscript
port.recv([flags:Number = 0]):Object
```

## Parameters

- `flags` — Zero or omission uses the channel’s default. [NOWAIT](../channel.NOWAIT.md) probes immediate availability where supported.

## Result and errors

Returns the next value, decoded into the receiver. A `NOWAIT` read of an empty open queue or file EOF returns `undefined`, which can also be a message value. A blocking memory receive waits until data, cancellation or closure. A closed empty memory queue is an error. For a file, a blocking receive reports EOF as an error.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Prints `42` followed by `undefined`.

```actionscript
var port = channel.create(1);
port.send(42);
trace(port.recv());
trace(port.recv(channel.NOWAIT));
port.close();
```

[Channel.send](Channel.send.md) · [Channel.ready](Channel.ready.md) · [Provider guide](../../../../flashVM/doc/AS_CHANNEL_OPTIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
