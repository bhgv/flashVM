# flash.concurrent.Mutex.lock()

[Русский](AVM2_MUTEX_LOCK.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function lock():void
```

No arguments or return value. Acquire the receiver in FIFO order, or increment recursion if the caller already owns it. May block; cancellation, native wait failure and the primordial 15 s ceiling interrupt the wait. Overflow raises IllegalOperationError. Pair each successful acquisition with unlock().

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
m.lock();
try { /* protected work */ } finally { m.unlock(); }
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
