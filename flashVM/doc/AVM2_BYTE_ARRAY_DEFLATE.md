# ByteArray.deflate

[Русский](AVM2_BYTE_ARRAY_DEFLATE.ru.md) · [Compression overview](AVM2_BYTE_ARRAY_COMPRESSION.md)

`flash.utils.ByteArray.deflate():void`

Encode the entire local ByteArray using raw DEFLATE (RFC 1951).
Availability: FP10.0. No parameters.

Returns void. On success with nonempty input, `position` becomes the new length;
`endian` and `objectEncoding` are unchanged. Empty input is a no-op.
Bytes are owned by the receiver. This is synchronous, owner-thread-only;
the configured allocation and work limits apply. Wrong arity:
ArgumentError 1063. Missing versioned method: ReferenceError 1069.
Shrinking subscribed domain memory below 1024 bytes: RangeError 1506.
Failure leaves bytes and cursor unchanged. Memory/work exhaustion propagates
the VM status; no partial buffer is published.

See the [round-trip example and limits](AVM2_BYTE_ARRAY_COMPRESSION.md),
[dispatch](../src/avm2/byte_array_compression.cpp) and
[ABC regression](../tests/avm2_byte_array_compression.cpp).
