# Async

[Русский](../ru/Async.md)

Schedule work on the movie owner or launch code on a worker with its own heap. Use [post](Async.post.md) for a callback on a later owner turn and [run](Async.run.md) for independent work.

![Async owner queue and detached worker](../images/async-en.svg)

## Result and errors

A scheduled post has a numeric ID. A detached task has a [task object](AsyncTask.md) with its own polling, notification and cancellation methods.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

[Async.cancel](Async.cancel.md) · [Async.wait](Async.wait.md) · [Provider guide](../../../flashVM/doc/ASINC_TASK.md)
