# Channel

[Русский](../../ru/types/Channel.md)

A queue returned by [channel.create](../channel.create.md). Use a memory queue to send values between contexts in one FlashVM process.

## Result and errors

A memory queue retains a graph snapshot per message and delivers through [send](Channel.send.md) and [recv](Channel.recv.md). Use [close](Channel.close.md) when producers have finished. The file adapter and same-context reference queue have their own format and close behavior, described in the factory reference.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Channel.pending](Channel.pending.md) · [Channel.ready](Channel.ready.md) · [Channel.waitDirections](Channel.waitDirections.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
