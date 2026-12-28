# Worker.setSharedProperty

[Русский](AVM2_WORKER_SET_SHARED.ru.md) · [Standard Workers](AVM2_STANDARD_WORKERS.md) · [Implementation](../src/avm2/standard_worker_properties.cpp)

Available to AS3 FP11.4/SWF17 in a supported context.

```actionscript
setSharedProperty(key:String, value:*):void
```

Copies the key and detached value into the target identity. Supports undefined, null, Boolean, Number, counted strings including embedded NUL, [callback-free AMF3 objects and direct MessageChannel tokens](AVM2_MESSAGE_CHANNEL.md). Unsupported native objects/metadata are rejected; invalid key/value gives ArgumentError 2004. Each string/key or AMF3 wire packet is limited to 65536 bytes, up to 64 keys per worker; a replacement does not consume another key. Budget/memory failure reports OUT_OF_MEMORY, unchanged prior entry. No return value.

Call from an admitted script (see declarations in the overview):

```actionscript
w.setSharedProperty("payload", 42);
```

[Regression](../tests/avm2_standard_workers.cpp) · [Limits and lifetime](AVM2_STANDARD_WORKERS.md#architecture-lifetime-and-limits).
