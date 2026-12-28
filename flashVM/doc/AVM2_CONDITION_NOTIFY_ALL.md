# flash.concurrent.Condition.notifyAll()

[Русский](AVM2_CONDITION_NOTIFY_ALL.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function notifyAll():void
```

No arguments or result. Caller must own the associated Mutex. Moves all current eligible waiters into the mutex FIFO in original order. Does not release ownership, wait, or store notifications for future waiters. Non-owner raises IllegalOperationError.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
m.lock();
changed.notifyAll();
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
