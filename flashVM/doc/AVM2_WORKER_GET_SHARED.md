# Worker.getSharedProperty

[Русский](AVM2_WORKER_GET_SHARED.ru.md) · [Standard Workers](AVM2_STANDARD_WORKERS.md) · [Implementation](../src/avm2/standard_worker_properties.cpp)

Available to AS3 FP11.4/SWF17 in a supported context.

```actionscript
getSharedProperty(key:String):*
```

Returns a primitive or AMF3 copy, or an owner-local MessageChannel identity from the named target worker record; missing key gives undefined. Invalid/non-string key or more than 65536 key bytes gives ArgumentError 2004. Locks only during detached copy; decoded output belongs to the calling context. Memory or work-budget failure is explicit; never returns another heap pointer.

Call from an admitted script (see declarations in the overview):

```actionscript
trace(Worker.current.getSharedProperty("payload"));
```

[Regression](../tests/avm2_standard_workers.cpp) · [Limits and lifetime](AVM2_STANDARD_WORKERS.md#architecture-lifetime-and-limits).
