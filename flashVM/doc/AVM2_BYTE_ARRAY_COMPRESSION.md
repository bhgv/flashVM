# AVM2 ByteArray compression

[Русский](AVM2_BYTE_ARRAY_COMPRESSION.ru.md) · [AVM2 roadmap](AVM2_ROADMAP.md) · [SWF14–17](SWF17_SUBSET.md) · [SDK boundary](../external/lzma/README.md)

A local ByteArray can transform its complete binary contents in place, independently of
its current position, byte order or object encoding. Only a successful transform
replaces the owned storage. Compression is synchronous on the current VM owner thread.

| Operation | Minimum profile in FlashVM | Format |
| --- | --- | --- |
| [compress()](AVM2_BYTE_ARRAY_COMPRESS.md), [uncompress()](AVM2_BYTE_ARRAY_UNCOMPRESS.md) | FP9 | RFC 1950 zlib |
| [deflate()](AVM2_BYTE_ARRAY_DEFLATE.md), [inflate()](AVM2_BYTE_ARRAY_INFLATE.md) | FP10.0 | RFC 1951 raw DEFLATE |
| compress(algorithm), uncompress(algorithm) | FP11.4 / SWF17 | zlib, deflate, LZMA-alone |

`flash.utils.CompressionAlgorithm` is admitted from FP10.0: `ZLIB = "zlib"`,
`DEFLATE = "deflate"`; `LZMA = "lzma"` is admitted at FP11.4. The constants
are read-only. Availability follows the **calling** movie, including invocation
of a closure captured in a newer movie. The class name gate is shared with the
native AS3 compiler; it is not evidence that every member is statically checked.

FlashVM uses its existing zlib backend and the repository's pinned 7-Zip SDK.
LZMA-alone has five property bytes, an eight-byte little-endian **known**
uncompressed length, and the LZMA1 payload. The encoder writes an end marker.
The decoder accepts a complete exact-sized marked or markerless stream; it rejects
unknown/zero declared sizes, truncated streams and trailing bytes. Empty ByteArray
input is an unchanged no-op on all codecs. gzip, ZIP, xz and arbitrary SWF/ZWS
headers are not accepted as ByteArray codec formats.

LZMA accounts for source and destination capacity and SDK cumulative scratch
allocations within the configured ByteArray limit (default 64 MiB if unset).
Input/output bytes and encoder progress are charged to the current work scope.
The dictionary is capped for encoding (1 MiB maximum); for decoding the output
is the dictionary rather than allocating the advertised header size. This is
not the shared/atomic ByteArray storage model: concurrent access is not supported.
A live ApplicationDomain memory subscription prevents any transform shrinking
the result below 1024 bytes. Failures leave bytes, cursor and settings unchanged.

The optional-argument gate is an explicit FlashVM compatibility decision:
FP9–11.3 retain their existing no-argument compress/uncompress behavior; FP11.4
accepts all three strings. The historical AIR-specific selector behavior and
exact Adobe Player error/arity/empty-stream equivalence still need reference
runs. See the [Adobe AS declaration](https://github.com/adobe-flash/avmplus/blob/master/core/ByteArray.as)
and [Adobe API history](SWF_HISTORY.md). No AIR runtime is implied.

## Example and verification

```actionscript
import flash.utils.ByteArray;
import flash.utils.CompressionAlgorithm;
var bytes:ByteArray = new ByteArray();
bytes.writeUTFBytes("FlashVM");
bytes.compress(CompressionAlgorithm.LZMA); // FP11.4
bytes.uncompress(CompressionAlgorithm.LZMA);
trace(bytes.position, bytes.readUTFBytes(bytes.length)); // 0 FlashVM
```

Build and run `flashvm_tests_avm2_byte_array_compression`. It constructs
original ABC; no ASC checkout is needed. It verifies SWF9/10/16/17 in the
same owner context, AUTO and FP11.3 override, real interpreter/JIT, legacy
zlib, independent raw/LZMA fixtures, corrupt and oversized headers, reflection
and captured-call gates, domain-memory rollback and GC. For the independent
output decoder:

```sh
python3 flashVM/tests/avm2_byte_array_compression_oracle.py PATH_TO_TEST
```

[ABC regression](../tests/avm2_byte_array_compression.cpp) ·
[Python/liblzma oracle](../tests/avm2_byte_array_compression_oracle.py) ·
[Dispatch](../src/avm2/byte_array_compression.cpp) ·
[LZMA framing](../src/avm2/byte_array_lzma.cpp) · [raw/zlib](../src/avm2/byte_array_zlib.cpp).

[FP11.5 ByteArray CAS](AVM2_BYTE_ARRAY_ATOMIC.md): separate contract. [Shared compression since 0.2768](AVM2_BYTE_ARRAY_SHARED_CODECS.md): detached bounded transform and conditional publication.
