# thread.run

[Русский](../ru/thread.run.md)

Start a registered named ActionScript function on a separate OS thread with its own VM context.

## Syntax

```actionscript
thread.run(functionName:String, [input:Object], [sharedChannel:Channel]):Thread
```

## Contract

Pass the registered function name, a serializable input value, and optionally a shared channel. The worker receives a graph snapshot, preserving supported aliases and cycles. Its handle allows joining or requesting cancellation. Check the provider contract for transferable values and the worker’s lifetime.

## Availability

FlashVM extension · local and paired players · DisVM optional

## Example

```actionscript
function twice(value) {
    return value * 2;
}
var work = thread.run("twice", 21);
trace(work.join());
```

[Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md)
