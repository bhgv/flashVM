# flash.concurrent.Condition.wait(timeout)

[Русский](AVM2_CONDITION_WAIT.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function wait(timeout:Number = -1):Boolean
```

Requires ownership of the associated Mutex. timeout is milliseconds: -1 means no explicit timeout, 0 checks immediately, finite values through 2147483647 are supported; other values raise ArgumentError. Atomically releases every recursive level, queues the caller, waits for notification or elapsed timeout, then reacquires in FIFO order and restores depth. Returns true on explicit timeout, false on notification. Primordial 15 s hard limit includes reacquisition; cancellation or native failure may leave the mutex unowned by this caller. Non-owner raises IllegalOperationError.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
m.lock();
var expired:Boolean = changed.wait(50);
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
