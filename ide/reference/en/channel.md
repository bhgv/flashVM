# channel

[Русский](../ru/channel.md)

Create in-process queues, reference queues or serialized file channels. Choose the flags supported by the actual endpoint.

## Result and errors

[create](types/Channel.md) chooses the endpoint format. [NOWAIT](channel.NOWAIT.md) asks for a readiness probe, while [COPY](channel.COPY.md), [SRECORD](channel.SRECORD.md) and [SRECORD_DATA](channel.SRECORD_DATA.md) are for the indicated Styx channels.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Channel](types/Channel.md) · [ref](../../../flashVM/doc/AS_VARIABLE_REFS.md) · [Provider guide](../../../flashVM/doc/AS_CHANNEL_OPTIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
