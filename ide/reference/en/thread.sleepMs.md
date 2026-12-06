# thread.sleepMs

[Русский](../ru/thread.sleepMs.md)

Suspend the calling OS thread for a short delay. Use it inside a [worker](thread.run.md) when periodic work needs a pause. For event-driven work in an asinc task use [Async.wait](Async.wait.md).

## Syntax

```actionscript
thread.sleepMs(milliseconds:Number):Void
```

## Parameters

- `milliseconds` — Required finite nonnegative number, in milliseconds. Zero requests no delay. Fractional values are converted to microseconds and truncated. The upper bound depends on the native unsigned-long range.

## Result and errors

Returns no value. A negative, nonnumeric or too large argument is rejected. A cancelled worker exits the sleep with an error. The implementation checks cancellation between sleep requests of at most 1 ms. The OS may wake the thread later than requested. Calling from the movie owner pauses that owner's work.

## Availability

FlashVM extension. The camelCase name is available from 0.1990 and the previous spelling `thread.sleepms` still calls the same implementation. Works in a local FlashVM and in the paired build. DisVM is optional.

## Example

A named worker waits about 25 ms before returning its copied input. The owner joins when it needs the result.

```actionscript
function delayed(input) {
    thread.sleepMs(25);
    return input;
}
var job = thread.run("delayed", 42);
trace(job.join());
```

[Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md)
