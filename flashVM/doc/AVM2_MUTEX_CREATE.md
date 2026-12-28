# flash.concurrent.Mutex()

[Русский](AVM2_MUTEX_CREATE.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function Mutex()
```

Create a free recursive Mutex in the current group. No parameters. Returns a new local facade; native ID remains reserved until group teardown. Registry exhaustion returns allocation failure; detached extension workers cannot create a standard group.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
import flash.concurrent.Mutex;
var m:Mutex = new Mutex();
```

[Source / Исходник](../src/avm2/standard_sync.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
