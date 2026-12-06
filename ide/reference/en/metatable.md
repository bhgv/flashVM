# metatable

[Русский](../ru/metatable.md)

Attach FlashVM metadata to a value and retrieve the associated table later. Use it when code needs metadata that travels with supported value copies.

## Result and errors

[attach](metatable.attach.md) changes the association and [get](metatable.get.md) reads it. For primitives, assign the returned value. Object metadata belongs to the object identity and remains visible through its aliases.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[gc](gc.md) · [Provider guide](../../../flashVM/doc/FILE_CHANNELS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
