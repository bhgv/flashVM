# Thread

[Русский](../../ru/types/Thread.md)

Handle returned by [thread.run](../thread.run.md) and [thread.runSuspended](../thread.runSuspended.md). It belongs to the context that launched the named worker.

## Result and errors

Use [state](Thread.state.md) or [ret](Thread.ret.md) to poll and [join](Thread.join.md) to obtain the result after completion. The wrapper caches the decoded result. Reclaiming the wrapper requests stop and completes native thread cleanup. Keep it reachable until your explicit join.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Thread.id](Thread.id.md) · [Thread.start](Thread.start.md) · [Thread.stop](Thread.stop.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
