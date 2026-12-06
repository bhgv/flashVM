# thread.sleepUs

[Русский](../ru/thread.sleepUs.md)

Pause the calling OS thread. Use short sleeps in a detached worker while the movie continues running.

## Syntax

```actionscript
thread.sleepUs(microseconds:Number):Void
```

## Parameters

- `microseconds` — Finite nonnegative duration in microseconds. The runtime multiplies by 1 to obtain microseconds and truncates fractions. A value at or above the native unsigned-long bound divided by that factor is invalid.

## Result and errors

Returns `undefined` after the requested sleep or fails if the worker is cancelled. A zero value requests no delay. Sleep requests are split into pieces of at most 1 ms for cancellation checks. Actual scheduling can delay wake-up.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. Canonical name `sleepUs` from 0.1990, with compatible spelling `sleepus`.

## Example

Run in a local FlashVM host. The worker waits about 10 ms and the owner prints `42`.

```actionscript
function delay(value) {
    thread.sleepUs(10000);
    return value;
}
var job = thread.run("delay", 42);
trace(job.join());
```

[thread.sleepMs](thread.sleepMs.md) · [Thread.stop](types/Thread.stop.md) · [Async.wait](Async.wait.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
