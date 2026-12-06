# Channel.pending

[Русский](../../ru/types/Channel.pending.md)

Count the messages currently queued in memory.

## Syntax

```actionscript
port.pending():Number
```

## Result and errors

Returns a nonnegative integer snapshot. Producers and receivers can change it immediately. This call is unsupported for file channels.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Prints `2` before another participant can consume any messages.

```actionscript
var port = channel.create(2);
port.send(10);
port.send(32);
trace(port.pending());
port.close();
```

[Channel.ready](Channel.ready.md) · [Channel.capacity](Channel.capacity.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
