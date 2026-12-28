# ByteArray.compress

[Русский](AVM2_BYTE_ARRAY_COMPRESS.ru.md) · [Compression overview](AVM2_BYTE_ARRAY_COMPRESSION.md)

`flash.utils.ByteArray.compress(algorithm:String = "zlib"):void`

Encode the entire local ByteArray using zlib (RFC 1950), raw DEFLATE or LZMA-alone.
Availability: FP9 (no argument); FP11.4 permits one selector. Optional algorithm: exact case-sensitive string `zlib`, `deflate`, or `lzma` (FP11.4).

Returns void. On success with nonempty input, `position` becomes the new length;
`endian` and `objectEncoding` are unchanged. Empty input is a no-op.
Bytes are owned by the receiver. This is synchronous, owner-thread-only;
the configured allocation and work limits apply. Unknown selector: ArgumentError 2008; null/undefined: TypeError 1507. Wrong arity:
ArgumentError 1063. Missing versioned method: ReferenceError 1069.
Shrinking subscribed domain memory below 1024 bytes: RangeError 1506.
Failure leaves bytes and cursor unchanged. Memory/work exhaustion propagates
the VM status; no partial buffer is published.

See the [round-trip example and limits](AVM2_BYTE_ARRAY_COMPRESSION.md),
[dispatch](../src/avm2/byte_array_compression.cpp) and
[ABC regression](../tests/avm2_byte_array_compression.cpp).
