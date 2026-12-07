# thread.runSuspended

[Русский](../ru/thread.runSuspended.md)

Prepare a worker with a private input snapshot and hold it before executing the function.

## Syntax

```actionscript
thread.runSuspended(functionName:String[, input:Object]):Thread
```

## Parameters

- `functionName` — Exact name of an already registered ActionScript function. The private VM receives copied named definitions.
- `input` — Optional value, defaulting to `undefined`. Graph snapshots preserve cycles. A live `ref` continues to address its shared cell. Include `port.token` in the input for an additional channel.

## Result and errors

Returns a [Thread](types/Thread.md) in state `0`. [Start](types/Thread.start.md) or [join](types/Thread.join.md) releases the worker. A missing function, failed snapshot, invalid arguments or an exclusive filesystem mount prevent launch.

## Availability

FlashVM extension. Since 0.2015 input and result use separate private UniBus queues. Launch requires a [Styx service](../../../flashVM/doc/STYX_RPC_LOCAL_CHANNELS.md). A paired DisVM session uses the same service.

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
