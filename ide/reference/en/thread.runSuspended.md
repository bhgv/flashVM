# thread.runSuspended

[Русский](../ru/thread.runSuspended.md)

Prepare a worker with a private input snapshot and hold it before executing the function.

## Syntax

```actionscript
thread.runSuspended(functionName:String[, input:Object[, sharedChannel:Channel]]):Thread
```

## Parameters

- `functionName` — Exact name of an already registered ActionScript function. The private VM receives copied named definitions.
- `input` — Optional serializable value passed to the function. Omission passes `undefined`. Copying happens at this call, before `start()`.
- `sharedChannel` — Optional native [Channel](types/Channel.md) published in the worker as `sharedChannel`. Omit this argument for no sharing.

## Result and errors

Returns a [Thread](types/Thread.md) in state `0`. [Start](types/Thread.start.md) or [join](types/Thread.join.md) releases the worker. A missing function, failed snapshot, invalid arguments or an exclusive filesystem mount prevent launch.

## Availability

FlashVM extension, with camelCase `runSuspended` since 0.1990. Existing `run_suspended` is a compatible spelling. Use an ordinary FlashVM context with `fvm_extensions_install` and without an exclusive root mount.

## Example

Run in a local FlashVM host. The worker prints its original copied value `42` through the owner.

```actionscript
function readValue(input) {
    return input.value;
}
var data = [];
data.value = 42;
var job = thread.runSuspended("readValue", data);
data.value = 7;
trace(job.join());
```

[thread.run](thread.run.md) · [Thread.state](types/Thread.state.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
