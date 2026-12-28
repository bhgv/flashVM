# ByteArray.shareable (FP11.5)

[Русский](AVM2_BYTE_ARRAY_SHAREABLE.ru.md) · [CAS](AVM2_BYTE_ARRAY_ATOMIC.md) · [Worker](AVM2_STANDARD_WORKERS.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.md)

```actionscript
public function get shareable():Boolean
public function set shareable(value:Boolean):void
```

Since 0.2767, a caller with FP11.5/SWF18 or later can opt a local
`flash.utils.ByteArray` into a worker-group native shared arena. The default
is false. The feature is denied to older callers, including reflective access.
Direct ByteArray arguments to Worker.setSharedProperty and MessageChannel.send
transport a native group slot ID rather than an AMF byte copy. Decoding creates
a receiving-heap facade, with independent position, endian and objectEncoding
(default 0, bigEndian, AMF3); only backing bytes and length are shared.

```actionscript
var buffer:ByteArray = new ByteArray();
buffer.length = 1024;
buffer.shareable = true;
worker.setSharedProperty("counter", buffer);
// In the receiving worker: getSharedProperty("counter") as ByteArray.
// Atomically increment an aligned native int32:
var old:int;
do {
    old = buffer.atomicCompareAndSwapIntAt(0, -1, -1);
} while (buffer.atomicCompareAndSwapIntAt(0, old, old + 1) != old);
```

The counter example presumes a nonnegative counter that does not overflow.
In FlashVM, setting shareable=false snapshots the current backing into local
storage for that facade without changing other facades or outstanding IDs.
This policy, metadata defaults and exact historical error IDs still require
comparison against original Player/AIR.

## Native lifetime and limits

- Up to 64 published slots per group, never reused until arena destruction.
  Retained buffer capacities together cannot exceed the group's ByteArray
  limit. A failed publication or resize preserves existing bytes.
- The group and each facade retain the arena independently. A queued ID
  remains valid for the group lifetime; an old rooted facade remains safe
  after root replacement, but cannot transport its old ID into a new group.
- One native mutex serializes accesses in the arena. No guest coercion,
  callback or GC runs beneath it. CAS is serialized, not lock-free hardware
  CAS. Scalar stream I/O, indexed access, length, available bytes and native
  domainMemory instructions use guarded storage. A live domainMemory
  subscriber to any facade protects the shared minimum of 1024 bytes.
- readBytes/writeBytes and snapshots copy under a short read scope before
  writing the destination; this is not a transaction across two buffers.
  AMF3 and FileReference.save copy a bounded snapshot. Nested AMF ByteArrays
  lose shared identity. BitmapData.setPixels reads under a short scope.
- [Shared text, AMF and compression codecs](AVM2_BYTE_ARRAY_SHARED_CODECS.md) are admitted from 0.2768. Reads snapshot; compression publishes only if the backing still matches its snapshot. Legacy native consumers of raw buffers
  (including loader/stream, Stage3D, shader and audio paths) reject shared
  input and reserve admitted local buffers against later sharing; these
  conservative restrictions are not claimed as historical Player behavior.
  They remain on the roadmap for scoped access/snapshots and regression.

[Implementation](../src/avm2/byte_array_shared.cpp) ·
[Scoped interface](../src/avm2/byte_array_shared.hpp) ·
[Worker transport](../src/avm2/standard_worker_packet.cpp) ·
[Original regression](../tests/avm2_shared_byte_array.cpp).
