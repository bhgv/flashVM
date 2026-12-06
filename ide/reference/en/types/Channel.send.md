# Channel.send

[Русский](../../ru/types/Channel.send.md)

Enqueue one value on a memory channel or write one typed record to a file channel.

## Syntax

```actionscript
port.send(value:Object[, flags:Number = 0]):Boolean
```

## Parameters

- `value` — Any supported value or serializable graph. The in-memory channel copies application objects and preserves supported aliases within the copied object.
- `flags` — Zero or omission uses the channel’s default. On a memory channel, [NOWAIT](../channel.NOWAIT.md) attempts to send without waiting for space.

## Result and errors

Returns `true` after acceptance. A `NOWAIT` send to a full open memory queue returns `false`. A blocking send waits for space and observes cancellation. Closing the queue interrupts blocked senders. A file adapter can report an I/O or serialization error. A reference queue has its own readiness rules.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The first send prints `true` and the second prints `false`.

```actionscript
var port = channel.create(1);
trace(port.send(10, channel.NOWAIT));
trace(port.send(20, channel.NOWAIT));
port.close();
```

[Channel.recv](Channel.recv.md) · [Channel.close](Channel.close.md) · [Provider guide](../../../../flashVM/doc/AS_CHANNEL_OPTIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
