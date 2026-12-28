# ByteArray.atomicCompareAndSwapIntAt

[Русский](AVM2_BYTE_ARRAY_ATOMIC_INT.ru.md) · [CAS overview](AVM2_BYTE_ARRAY_ATOMIC.md)

```actionscript
public function atomicCompareAndSwapIntAt(byteIndex:int, expectedValue:int, newValue:int):int
```

Module: `flash.utils.ByteArray`, FP11.5/SWF18+. `byteIndex` is a byte offset,
nonnegative, aligned to four bytes; all four bytes must already exist.
`expectedValue` and `newValue` are signed int32 values. FlashVM uses native
word layout independently of `endian`. Returns the old signed word; writes
the replacement only if it equals expectedValue. Cursor, settings, length and
all other bytes remain unchanged. ArgumentError 2004 for negative/unaligned
index, RangeError 1506 for out-of-range, ArgumentError 1063 for wrong arity.
An older caller fails with ReferenceError 1069. No blocking on local storage.

```actionscript
var b:ByteArray = new ByteArray();
b.length = 4;
trace(b.atomicCompareAndSwapIntAt(0, 0, -7)); // 0
trace(b.atomicCompareAndSwapIntAt(0, 0, 1));  // -7, unchanged
```

Shared operations serialize via the [arena lock](AVM2_BYTE_ARRAY_SHAREABLE.md) since 0.2767. See
[length CAS](AVM2_BYTE_ARRAY_ATOMIC_LENGTH.md) and
[implementation](../src/avm2/byte_array_atomic.cpp).
