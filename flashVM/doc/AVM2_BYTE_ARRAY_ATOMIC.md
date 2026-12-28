# ByteArray compare-and-swap (FP11.5): local and shared storage

[Русский](AVM2_BYTE_ARRAY_ATOMIC.ru.md) · [Worker synchronization](AVM2_STANDARD_SYNC.md) · [ByteArray compression](AVM2_BYTE_ARRAY_COMPRESSION.md) · [Roadmap R23](SWF13_3D_ROADMAP.md)

Version 0.2766 introduces the two CAS methods of `flash.utils.ByteArray` for
**exclusively owned, local storage**. Both methods return the prior value,
whether the comparison succeeded or failed. Before inspecting the buffer,
FlashVM coerces every argument to AS3 `int` using the active calling frame;
the operation does not retain a raw storage pointer across guest conversions.

| Method | Purpose |
|---|---|
| [atomicCompareAndSwapIntAt](AVM2_BYTE_ARRAY_ATOMIC_INT.md) | Compare and optionally replace a native-layout signed 32-bit word |
| [atomicCompareAndSwapLength](AVM2_BYTE_ARRAY_ATOMIC_LENGTH.md) | Compare length and optionally resize within memory and domainMemory limits |

Both methods require FP11.5 (SWF18+) in the **calling** domain, not the domain
where a ByteArray or captured method was created. Their traits are fixed and
non-enumerable. Older callers cannot read or invoke them; reflection excludes
them. The signed-word operation uses the platform's native int32 layout, not
the stream `endian` property. Length resizing uses the existing bounded
allocation and work-budget pipeline, preserving a live domainMemory minimum.
On comparison mismatch no bytes or cursor are changed.

```actionscript
import flash.utils.ByteArray;
var bytes:ByteArray = new ByteArray();
bytes.length = 4;
var prior:int = bytes.atomicCompareAndSwapIntAt(0, 0, 7); // 0
trace(prior, bytes.atomicCompareAndSwapIntAt(0, 0, 5)); // 0 7
trace(bytes.atomicCompareAndSwapLength(4, 8), bytes.length); // 4 8
```

## Shared storage since 0.2767

Both methods now use the native arena lock when shareable=true; local operations remain unchanged. Direct Worker transport preserves backing identity. See [shareable](AVM2_BYTE_ARRAY_SHAREABLE.md) for scope, limits and remaining consumers. Historical and other-platform acceptance remain open.

## Verification

Run `flashvm_tests_avm2_byte_array_atomic` from the native test build.
Original SWF17/18 fixtures verify signed coercion and native byte layout
with both endian settings, exact returned values, mismatch, alignment,
out-of-range, invalid arity, growth/zero-fill, shrink/cursor, bounded rollback,
live domainMemory, reflection, old writes and captured calls. Linux x86-64
interpreter and native JIT are verified; exact historical Adobe error behavior
and physical platforms remain open.

[Implementation](../src/avm2/byte_array_atomic.cpp) ·
[ABC test](../tests/avm2_byte_array_atomic.cpp) ·
[Adobe AS3 reference](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/utils/ByteArray.html) ·
[AVMPlus native reference](https://github.com/adobe-flash/avmplus/blob/master/core/ByteArrayGlue.cpp).
