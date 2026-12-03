# task.onDone(callback)

[Русская версия](ASINC_ON_DONE.ru.md) · [Task guide](ASINC_TASK.md) · [Implementation](../src/standard/async_tasks.cpp)

Register a function on a task returned by `asinc` or `Async.run`. Keep the task
handle reachable until the notification is queued. A new registration replaces
the pending one. Pass `null` to remove it before it is queued. The method returns
`undefined` and rejects a missing argument or a non-function value other than
`null`.

The owner queues one invocation after it has received the completed task's
capture publications. The function receives the same `{done, status, value}`
snapshot as [`task.poll()`](ASINC_POLL.md) with `done` set to true. A failed
or cancelled task is delivered with its error status. A registration on a
completed task is also queued. The callback runs on the launching context
from its normal [timer dispatch](ASYNC.md) and can make another registration.

In the paired player, the worker wakes the host when it offers a new capture
publication or finishes. Embedded hosts deliver the callback by calling
[`fvm_timers_poll`](../include/flashvm/timers.h#L22) on the context owner.

```actionscript
var task = asinc { return 42; };
task.onDone(function(result) {
    if (!result.status) {
        trace(result.value);
    }
});
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
<!-- source-links:end -->
