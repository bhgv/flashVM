# Thread.stop

[Русский](../../ru/types/Thread.stop.md)

Request a cooperative stop, waking a worker that is still suspended.

## Syntax

```actionscript
job.stop():Void
```

## Result and errors

Returns `undefined` after recording the request. AVM1 checks at instruction checkpoints and supported blocking calls check during waits. Native callbacks must cooperate. There is no join in this operation. Use [join](Thread.join.md) to finish cleanup and observe a worker error.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[thread.stopRequested](../thread.stopRequested.md) · [Thread.state](Thread.state.md) · [AsyncTask.cancel](../AsyncTask.cancel.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
