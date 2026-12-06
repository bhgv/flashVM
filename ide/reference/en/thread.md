# thread

[Русский](../ru/thread.md)

Start a named function in a private VM context on its own OS thread. Use the returned [Thread](types/Thread.md) to start, stop, inspect or join the worker.

## Result and errors

The worker receives copied input and optionally an in-process channel. For lexical captures and an owner callback, use [Async](Async.md). In a movie with an exclusive filesystem mount, use [Async.run](Async.run.md) or `asinc` to retain mounted VFS access.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[thread.run](thread.run.md) · [thread.runSuspended](thread.runSuspended.md) · [thread.join](thread.join.md) · [thread.sleepMs](thread.sleepMs.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
