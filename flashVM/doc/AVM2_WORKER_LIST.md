# WorkerDomain.listWorkers

[Русский](AVM2_WORKER_LIST.ru.md) · [Standard Workers](AVM2_STANDARD_WORKERS.md) · [Implementation](../src/avm2/standard_workers.cpp)

Available to AS3 FP11.4/SWF17 in a supported context.

```actionscript
listWorkers():Vector.<Worker>
```

No arguments. Returns a new mutable typed vector of all RUNNING identities observed in one locked snapshot, including the primordial worker. Elements are stable local facades; later state changes do not modify the vector. Allocation can fail. The method is available in all standard group participants.

Call from an admitted script (see declarations in the overview):

```actionscript
trace(WorkerDomain.current.listWorkers().length);
```

[Regression](../tests/avm2_standard_workers.cpp) · [Limits and lifetime](AVM2_STANDARD_WORKERS.md#architecture-lifetime-and-limits).
