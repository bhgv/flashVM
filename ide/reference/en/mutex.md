# mutex

[Русский](../ru/mutex.md)

Create and inspect local native mutex objects. A mutex is shared by the VM contexts that hold the same capability inside one FlashVM process.

## Result and errors

Use [`new Mutex()`](types/Mutex.md) to create a [Mutex](types/Mutex.md) and [list](mutex.list.md) to inspect wrappers in the current context. Use a short critical section between [set](types/Mutex.set.md) and [reset](types/Mutex.reset.md).

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Channel](types/Channel.md) · [thread.id](thread.id.md) · [Provider guide](../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
