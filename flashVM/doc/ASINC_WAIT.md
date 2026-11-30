# Async.wait()

[Русская версия](ASINC_WAIT.ru.md) · [Task guide](ASINC_TASK.md)

Call `Async.wait()` inside an executing `asinc` body with lexical captures. It
blocks that worker on a native condition until its launching context publishes
a change through the usual capture exchange. One call consumes the latest
notification. Several writes can arrive as one publication, so check the
captured condition again after waking.

The call returns `undefined` after applying the regular capture exchange.
An argument, a call from the launching context, or a worker without captures
returns an invalid-argument error. A stop request or capture conflict
interrupts the wait with an error and signals the same condition. The worker
submits changes to its captured bindings before parking. The launching context continues
running and should keep servicing its timer or frame synchronization.

```actionscript
var command = "";
var task = asinc {
    while (!command) {
        var changed = Async.wait();
    }
    return command;
};
command = "commit";
```

The implementation belongs to [the capture exchange](../src/standard/async_capture.cpp).
