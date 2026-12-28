# WorkerDomain.createWorker

[Русский](AVM2_WORKER_CREATE.ru.md) · [Standard Workers](AVM2_STANDARD_WORKERS.md) · [Implementation](../src/avm2/standard_worker_launch.cpp)

Available to AS3 FP11.4/SWF17 in a supported context.

```actionscript
createWorker(swf:ByteArray, giveAppPrivileges:Boolean = false):Worker
```

Creates a NEW worker from a complete, validated SWF copied from swf; position and later edits do not affect it. giveAppPrivileges is ignored (no privilege grant). Returns null at the 16-identity limit; invalid SWF gives ArgumentError 2004, non-ByteArray TypeError 1034, nested creation IllegalOperationError 1511; retained-byte exhaustion reports OUT_OF_MEMORY. Only the primordial context can create. Does not launch.

Call from an admitted script (see declarations in the overview):

```actionscript
var w:Worker = WorkerDomain.current.createWorker(swfBytes);
```

[Regression](../tests/avm2_standard_workers.cpp) · [Limits and lifetime](AVM2_STANDARD_WORKERS.md#architecture-lifetime-and-limits).
