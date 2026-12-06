# thread.stopRequested

[Русский](../ru/thread.stopRequested.md)

Check whether the current worker has received a cooperative stop request.

## Syntax

```actionscript
thread.stopRequested():Boolean
```

## Result and errors

Returns `true` while the current worker has a pending stop request, and `false` for a context with no worker or no pending request. It returns immediately. AVM1 execution also checks cancellations at safe points, so an observed stop can terminate the task before this call runs.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The ordinary movie owner prints `false`.

```actionscript
trace(thread.stopRequested());
```

[Thread.stop](types/Thread.stop.md) · [AsyncTask.cancel](AsyncTask.cancel.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
