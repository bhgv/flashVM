# flash.concurrent.Mutex.tryLock()

[Русский](AVM2_MUTEX_TRY_LOCK.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function tryLock():Boolean
```

No arguments. Returns true when acquisition or recursive acquisition succeeds; false when another owner or an earlier waiter prevents acquisition. Does not wait. Overflow raises IllegalOperationError; cancellation interrupts the operation. Unlock once on each true result.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
if (m.tryLock()) {
    try { /* protected work */ } finally { m.unlock(); }
}
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
