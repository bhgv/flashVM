# thread.run

[Русский](../ru/thread.run.md)

Start a registered named ActionScript function on a separate OS thread with its own VM context.

## Syntax

```actionscript
thread.run(functionName:String, [input:Object]):Thread
```

## Parameters

- `functionName` — Exact name of a registered ActionScript function.
- `input` — Optional value, defaulting to `undefined`. Graph snapshots preserve cycles. A live `ref` continues to address its shared cell. Include `port.token` in the input for an additional channel.

## Result and errors

Returns an active [Thread](types/Thread.md). The worker has its own heap and receives copies of named function definitions. Invalid arguments, a missing function, a failed snapshot or an exclusive filesystem mount prevent launch. Use [join](types/Thread.join.md) to retrieve the result and observe execution errors.

## Availability

FlashVM extension. Since 0.2015 input and result use separate private UniBus queues. Launch requires a [Styx service](../../../flashVM/doc/STYX_RPC_LOCAL_CHANNELS.md). A paired DisVM session uses the same service.

## Example

In a local player, the owner prints `42` after the worker finishes.

```actionscript
function twice(value) {
    return value * 2;
}
var work = thread.run("twice", 21);
trace(work.join());
```

[Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md)
