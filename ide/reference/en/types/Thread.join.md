# Thread.join

[Русский](../../ru/types/Thread.join.md)

Wait for a named-function worker and receive its value in the caller’s context.

## Syntax

```actionscript
job.join():Object
```

## Result and errors

Starts the worker if it is suspended, then waits for completion. Returns the decoded value and caches it for future [ret](Thread.ret.md) or join calls. Worker errors propagate. Joining from the same worker is invalid. If the joining worker is cancelled, it asks the worker it is waiting on to stop.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Thread](Thread.md) · [thread.join](../thread.join.md) · [Thread.stop](Thread.stop.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
