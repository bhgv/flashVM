# AsyncTask

[Русский](../ru/AsyncTask.md)

An owner-side object returned by [Async.run](Async.run.md) or an `asinc` task expression. Keep a reference while you need its completion result or notification.

## Result and errors

Use [poll](AsyncTask.poll.md) for a snapshot, [onDone](AsyncTask.onDone.md) for delivery on the owner and [cancel](AsyncTask.cancel.md) to request a cooperative stop. The numeric status is an `FVM_Result`. A successful result has status `0`.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

[Provider guide](../../../flashVM/doc/ASINC_TASK.md) · [Implementation](../../../flashVM/src/standard/async_tasks.cpp)
