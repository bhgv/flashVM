# flash.concurrent.Condition.mutex

[Русский](AVM2_CONDITION_MUTEX.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function get mutex():Mutex
```

Read-only property, no parameters. Returns the same local facade as the associated Mutex, materializing and pinning it lazily if necessary. Neither acquires nor releases ownership. A stale condition fails; allocation failure is possible.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
trace(changed.mutex === m);
```

[Source / Исходник](../src/avm2/standard_sync.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
