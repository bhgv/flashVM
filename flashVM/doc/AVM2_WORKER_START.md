# Worker.start

[Русский](AVM2_WORKER_START.ru.md) · [Standard Workers](AVM2_STANDARD_WORKERS.md) · [Implementation](../src/avm2/standard_worker_launch.cpp)

Available to AS3 FP11.4/SWF17 in a supported context.

```actionscript
start():void
```

No arguments or return value. The primordial caller starts a NEW non-primordial worker asynchronously. Duplicate launch, launch of the primordial worker or launch by a child raises IllegalOperationError 1511. Native thread allocation failures are returned by the execution service. Startup completion changes state to running; poll for workerState.

Call from an admitted script (see declarations in the overview):

```actionscript
w.start();
```

[Regression](../tests/avm2_standard_workers.cpp) · [Limits and lifetime](AVM2_STANDARD_WORKERS.md#architecture-lifetime-and-limits).
