# fvm_ane_read_descriptor

[Русский](FVM_ANE_READ_DESCRIPTOR.ru.md) · [AIR runtime](AIR_RUNTIME.md#ane-container) · [R55 roadmap](AIR_COMPATIBILITY_ROADMAP.md)

Read the original XML descriptor from an AIR native extension archive before
deciding whether an implementation can be imported. This is a host inspection
operation, not an extension loader and not the native FlashVM package format.

## Syntax

```c
#include "flashvm/ane.h"

FVM_Result fvm_ane_read_descriptor(const void *archive, size_t archive_size,
    void *output, size_t capacity, size_t *written);
```

Link with flashvm (including its bundled zlib). No VM context, feature flags or
system ZIP library are needed.

| Parameter | Meaning |
| --- | --- |
| archive | Borrowed contiguous ANE bytes, non-null, valid throughout the call. |
| archive_size | Exact input size in bytes, including ZIP directory/end/comment. |
| output | Writable caller-owned contiguous byte buffer, non-null. May overlap the archive; no trailing NUL is added. |
| capacity | Available output bytes, at least the decoded descriptor length for success. |
| written | Non-null separate writable size_t, not overlapping either buffer; receives the decoded byte count only on success. |

## Results and limits

- [FVM_OK](../include/flashvm/flashvm.h#L44): exactly one case-sensitive `META-INF/ANE/extension.xml` found; its
  stored or raw-DEFLATE payload copied after length and CRC-32 verification.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): null pointer or insufficient output capacity.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): well-framed supported central directory without that exact path.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): split/ZIP64 directory or selected descriptor ZIP64 fields,
  encryption or other unsupported method/flags. ZIP64 sentinels are not
  interpreted as extended sizes.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45): malformed/ambiguous end, directory mismatch, duplicate descriptor,
  inconsistent local header, invalid compressed stream, CRC failure, zero-size
  descriptor or descriptor beyond the implementation budget.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): temporary decode allocation failed.

The selected descriptor is limited to 256 KiB decoded and 512 KiB encoded.
ZIP32's 65,535 entry-count sentinel is unsupported (at most 65,534 central
records), and the end comment has the ZIP32 65,535-byte limit. Central record
framing is checked; only the selected entry has its local header, payload and
optional streaming trailer validated. DEFLATE uses decoded length + 1 bytes
of scratch plus bounded zlib state. Failure does not modify either output.
Calls are synchronous, do not perform I/O, and independent buffers can be used
on different native threads.

This is not general ZIP validation, XML parsing, signature verification, trust
evaluation, extraction or ABI checking. No path is opened, no library is
loaded and no file is created; other archive entries are not decompressed.
Never use a successful result as permission to execute a package.

## Example

With already-read ANE bytes (buffer and size), allocate inspection space and
retain the original XML's exact byte length:

```c
unsigned char *xml = (unsigned char *)malloc(FVM_ANE_DESCRIPTOR_LIMIT);
size_t length = 0;
FVM_Result result;
if (!xml)
{
    return FVM_OUT_OF_MEMORY;
}
result = fvm_ane_read_descriptor(buffer, size, xml,
    FVM_ANE_DESCRIPTOR_LIMIT, &length);
if (result == FVM_OK)
{
    fwrite(xml, 1, length, stdout);
}
free(xml);
return result;
```

Include stdlib.h and stdio.h for this example. Treat the displayed bytes as
untrusted data, not a C string. To reproduce using a source-only generated
archive, build and run the test:

```sh
cmake --build build --target flashvm_tests_ane_archive
cd build
ctest -R '^flashvm_tests_ane_archive$' --output-on-failure
```

The [test](../tests/ane_archive.c) builds its own ZIP records and checks
stored/DEFLATE, streaming, duplicate paths, mismatches, bad CRC, truncated
input, capacity and descriptor limits. See the [implementation](../src/capi/ane_archive.c).
[Next: select platform metadata from XML](FVM_ANE_SELECT_PLATFORM.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ANE_DESCRIPTOR_LIMIT` | macro / define | [include/flashvm/ane.h:13](../include/flashvm/ane.h#L13) |
| `fvm_ane_read_descriptor` | function | [include/flashvm/ane.h:32](../include/flashvm/ane.h#L32) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
