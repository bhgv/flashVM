# Worker.terminate

[Русский](AVM2_WORKER_TERMINATE.ru.md) · [Standard Workers](AVM2_STANDARD_WORKERS.md) · [Implementation](../src/avm2/standard_worker_launch.cpp)

Available to AS3 FP11.4/SWF17 in a supported context.

```actionscript
terminate():Boolean
```

No arguments. Requests cooperative cancellation; true means a new stop request was accepted, not that join completed. Returns false for primordial, unstarted, terminated or already stopping workers. The owner eventually joins finished native handles; no forcible OS termination. Check state or workerState.

Call from an admitted script (see declarations in the overview):

```actionscript
if (w.terminate()) trace("stop requested");
```

[Regression](../tests/avm2_standard_workers.cpp) · [Limits and lifetime](AVM2_STANDARD_WORKERS.md#architecture-lifetime-and-limits).
