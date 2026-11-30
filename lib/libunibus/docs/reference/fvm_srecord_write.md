# fvm_srecord_write

Copyright (c) 2026 bhgv — reference annotations; original component licenses remain applicable.

[Русский](fvm_srecord_write.ru.md) · [Index](../index.md)

## Syntax

```c
#include <flashvm/srecord.h>

FVM_SResult fvm_srecord_write(
    unsigned long tag, const void *payload, size_t size, unsigned char *out, size_t capacity, size_t *used);
```

## Library

Unibus::wire; C89, no OS/allocator/threads

## Parameters

| Parameter | Declaration | Meaning and constraints |
| --- | --- | --- |
| `tag` | `unsigned long tag` | Unsigned direction-local tag, 0..0xffffffff; transport tag 0 is service-owned. |
| `payload` | `const void *payload` | Borrowed opaque bytes, possibly nested records; disjoint from output/state. |
| `size` | `size_t size` | Payload bytes; tag+payload must fit the body profile bound. |
| `out` | `unsigned char *out` | Caller-owned writable destination for the complete checked record. |
| `capacity` | `size_t capacity` | Accessible destination bytes; insufficient space reports LIMIT. |
| `used` | `size_t *used` | Complete encoded byte count on OK; unchanged on failure. |

## Description

fvm_srecord_write: canonical integers, bounded S-record framing and checksum validation.

### Preserved implementation/header contract

The wire carries the CRC5 and length width, length `L`, record
CRC, tag and payload. `L` counts the record CRC, encoded tag and payload.
The record CRC covers the tag and payload. The C API’s 16 MiB quota
counts the tag and payload. Buffers must be disjoint. Failure leaves
output and `used` unchanged.

## Return value

`FVM_SResult`; direct result constants in this body: see Description and the implementation. Forwarded results preserve the called API's status.

## Errors and ownership

Honor the exact contract above, including input/output overlap, capacity, cancellation and disposal rules. A protocol acknowledgement, a native queue result and a completed remote effect are different outcomes. Never infer a permission grant from a notification or automatically replay an uncertain write.

## Availability

Unibus::wire; C89, no OS/allocator/threads

## Example

Actual call-site excerpt; its enclosing source provides variable initialization and cleanup.

```c
result = fvm_srecord_write(0, metadata, metadata_size, wire, sizeof(wire), &wire_size);
```

[Complete calling context](../../examples/nested.c#L78)

## See also

- [Implementation: protocol/sunified.c:186](../../protocol/sunified.c#L186)
- [Public declaration](../../include/flashvm/srecord.h)
- [API index](../index.md)
- [Protocol and lifetime](../protocol.md)
- [Main-project help](https://github.com/bhgv/flashVM/blob/master/flashVM/examples/embedding/srecords/README.md)
