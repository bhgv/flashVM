# gc

[Русский](../ru/gc.md)

Inspect the current context’s object heap and change the collection policy. The collector follows reachable object references and can reclaim unreachable cycles.

## Result and errors

Use [count](gc.count.md) to sample the heap, [mode](gc.mode.md) and [state](gc.state.md) to control the allocation threshold, or [collect](gc.collect.md) for a synchronous full pass. Collection can run finalizers.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[gc.step](gc.step.md) · [metatable.attach](metatable.attach.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/gc/mark_sweep/api.cpp)
