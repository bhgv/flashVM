# ByteArray.atomicCompareAndSwapLength

[Русский](AVM2_BYTE_ARRAY_ATOMIC_LENGTH.ru.md) · [CAS overview](AVM2_BYTE_ARRAY_ATOMIC.md)

```actionscript
public function atomicCompareAndSwapLength(expectedLength:int, newLength:int):int
```

Module: `flash.utils.ByteArray`, FP11.5/SWF18+. Length arguments are signed
int values in bytes. Returns the prior length; on equality with expectedLength
resizes to newLength. A mismatch does not allocate or alter the cursor.
Matching negative newLength or prior length above INT32_MAX raises RangeError
1506. Growth zero-fills new bytes; shrinking discards the suffix. Cursor is
clamped to the new length, as in the FlashVM length setter.
A live domainMemory subscription prevents shrinking below its minimum.
Memory/work-limit failure leaves the data and cursor unchanged. Wrong arity
raises ArgumentError 1063; old caller raises ReferenceError 1069.
Local operation does not wait on other workers.

```actionscript
var b:ByteArray = new ByteArray();
trace(b.atomicCompareAndSwapLength(0, 8)); // 0
trace(b.atomicCompareAndSwapLength(0, 2)); // 8 (mismatch)
trace(b.length); // 8
```

Shared storage uses the [arena lock and aggregate cap](AVM2_BYTE_ARRAY_SHAREABLE.md) since 0.2767. See
[word CAS](AVM2_BYTE_ARRAY_ATOMIC_INT.md) and
[implementation](../src/avm2/byte_array_atomic.cpp).
