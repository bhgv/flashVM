# flash.concurrent.Condition.notify()

[Русский](AVM2_CONDITION_NOTIFY.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function notify():void
```

No arguments or result. Caller must own the associated Mutex. Moves the oldest current waiter to the mutex acquisition FIFO, skipping canceled workers; no effect if none. Does not release ownership or block. Non-owner raises IllegalOperationError.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
m.lock();
changed.notify();
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
