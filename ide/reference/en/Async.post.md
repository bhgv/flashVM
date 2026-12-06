# Async.post

[Русский](../ru/Async.post.md)

Queue one callback for a later poll on the movie owner thread.

## Syntax

```actionscript
Async.post(callback:Function[, ...args]):Number
```

## Parameters

- `callback` — A function in this FlashVM context. Its return value is ignored.
- `...args` — Optional positional arguments. The queue retains supplied values until delivery or cancellation. Objects keep their identity in this context.

## Result and errors

Returns the numeric ID to pass to [Async.cancel](Async.cancel.md). Delivery runs during the owner timer poll even while the timeline is stopped. A post made inside a callback waits for a subsequent poll. Invalid callbacks or a full scheduler queue fail at submission.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

The next owner poll prints `42`.

```actionscript
var job = Async.post(function(value) {
    trace(value);
}, 42);
```

[Async.run](Async.run.md) · [Provider guide](../../../flashVM/doc/ASYNC.md) · [Implementation](../../../flashVM/src/standard/timers.cpp)
