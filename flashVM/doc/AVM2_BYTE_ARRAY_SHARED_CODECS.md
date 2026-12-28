# Shared ByteArray codecs (FP11.5)

[Русский](AVM2_BYTE_ARRAY_SHARED_CODECS.ru.md) · [Shared storage](AVM2_BYTE_ARRAY_SHAREABLE.md) · [Compression contract](AVM2_BYTE_ARRAY_COMPRESSION.md) · [CAS](AVM2_BYTE_ARRAY_ATOMIC.md)

Version 0.2768 admits UTF, multibyte, toString, AMF0/AMF3 and the existing
zlib/raw DEFLATE/LZMA methods on shareable ByteArray instances. Method
availability, argument lists, endian rules, charset spelling and AMF encoding
remain those of the caller profile. Sharing does not add a method to an older
profile. The facade's cursor and objectEncoding remain owner-local.

| Methods | Shared access and errors |
|---|---|
| readUTF(), readUTFBytes(length:uint), toString() | Read a stable counted snapshot under the arena lock; decode after unlock. readUTF keeps the existing two-byte prefix consumption on EOF. toString does not change position. |
| writeUTF(value:String), writeUTFBytes(value:String) | Coerce before acquiring the lock, grow and write the complete field under it. The UTF length limit is 65535 encoded bytes. |
| readMultiByte(length:uint,charSet:String), writeMultiByte(value:String,charSet:String) | Same charset table as local storage; detached read or encoded write. |
| readObject(), writeObject(value:*) | AMF0/AMF3, stable source bytes or staged output. Guest serialisation callbacks run outside the arena lock. Nested ByteArray values are AMF copies. A reentrant change of the owner's cursor aborts the outer AMF operation. |
| compress(algorithm:String="zlib"), uncompress(algorithm:String="zlib"), deflate(), inflate() | See the [algorithm and version contracts](AVM2_BYTE_ARRAY_COMPRESSION.md). Snapshot, transform, then conditionally publish. |

```actionscript
import flash.utils.ByteArray;
var shared:ByteArray = new ByteArray();
shared.shareable = true;
shared.writeUTF("Hello");
shared.position = 0;
trace(shared.readUTF()); // Hello
shared.compress("zlib");
shared.uncompress("zlib");
trace(shared.readUTF()); // Hello
```

## Concurrency, limits and failure

Reads observe a single captured range even if another Worker subsequently
resizes the backing. After a successful decode, only this facade's position
moves. Writes to its backing are serialized at the native commit; staged
AMF encoding is not a transaction over its input object graph.
A reentrant shareable toggle is rejected during a borrowed codec (a no-op is
permitted); no guest coercion, callback or allocation in the guest heap occurs
while the native arena lock is held.

For compression, the snapshot and result capacities together must fit the
calling ByteArray limit. LZMA additionally uses its existing remaining scratch
budget; upstream zlib internal workspace and the arena's existing backing
are separate from the detached snapshot/output limit. At publication, compare
length and content against the original snapshot under the arena lock; if
different, throw IllegalOperationError without overwriting the changed data.
An intervening byte-identical update is immaterial. No automatic retry.
A transform that cannot meet the aggregate arena capacity or a living
domainMemory subscription (1024-byte minimum) fails without publishing.
Malformed compressed input retains the existing IO error; budget or native
allocation failure preserves the backing and cursor. The successful compressor
sets the local cursor to output length; decompressor sets it to zero.

This is a FlashVM conflict policy, not a claim about exact Adobe concurrency
semantics. Historical and multi-platform acceptance remain open. Native
loader, shader, audio and GPU raw-buffer consumers still have their separately
documented restrictions.

## Verification

Run the native `flashvm_tests_avm2_shared_byte_array_codecs` regression:
original SWF18 guest calls exercise two facades with UTF/CP1251,
AMF0/AMF3 (including a self-snapshot), all three compression formats, EOF,
malformed stream, deterministic stale-snapshot conflict, domain floor,
aggregate capacity and reentrant attachment guard. Repeat in interpreter and
native JIT; older local codec and AMF regressions remain independent.

[Snapshot and conditional publication](../src/avm2/byte_array_shared_snapshot.cpp) ·
[Text](../src/avm2/byte_array_data.cpp) · [Charset](../src/avm2/byte_array_charset.cpp) ·
[AMF](../src/avm2/byte_array_amf.cpp) · [zlib](../src/avm2/byte_array_zlib.cpp) ·
[LZMA](../src/avm2/byte_array_lzma.cpp) · [Regression](../tests/avm2_shared_byte_array_codecs.cpp).
