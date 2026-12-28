# flash.concurrent.Mutex.unlock()

[Русский](AVM2_MUTEX_UNLOCK.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function unlock():void
```

No arguments or result. Only the owning worker can decrement recursion. At zero, ownership is released and waiters wake; the oldest eligible waiter acquires next. Non-owner raises IllegalOperationError. Does not block.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
m.lock();
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
