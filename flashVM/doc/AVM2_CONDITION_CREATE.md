# flash.concurrent.Condition(mutex)

[Русский](AVM2_CONDITION_CREATE.ru.md) · [Synchronization overview](AVM2_STANDARD_SYNC.md)

```actionscript
public function Condition(mutex:Mutex)
```

Creates a new condition bound to mutex, which must be an exact live local facade of the same Worker group. Returns a new local facade; the native record remains until group teardown. Wrong type/association raises ArgumentError; registry exhaustion returns allocation failure. No blocking.

Available in the FP11.5 profile (SWF18+) in a standard group. Both interpreter and JIT verified on Linux x86-64. The example uses an existing local Mutex `m` and Condition `changed` unless constructed here. Historical error IDs and other ports remain open.

```actionscript
import flash.concurrent.Condition;
var changed:Condition = new Condition(m);
```

[Source / Исходник](../src/avm2/standard_sync.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
