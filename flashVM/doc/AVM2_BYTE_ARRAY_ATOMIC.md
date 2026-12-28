# ByteArray compare-and-swap (FP11.5): local-storage stage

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

## Explicitly not shared yet

This does not implement `ByteArray.shareable` or inter-worker hardware
atomics. Passing a ByteArray through Worker properties or MessageChannel
still copies its AMF3 contents; CAS does not synchronize those copies.
Local storage needs no cross-thread load/store instruction.

A subsequent shared-storage stage must ensure stable native buffer lifetime
and serialize (or use an equivalent safe-point protocol for) all consumers:
indexed access, read/write methods, compression, AMF, domainMemory/JIT raw
accesses, snapshots, media, texture uploads and host services. In particular,
a live native pointer must not survive another thread's resize or detach.
An isolated CAS lock alone would not meet that requirement. Do not mark the
shared/atomic-memory roadmap task complete until the cross-worker tests pass.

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
