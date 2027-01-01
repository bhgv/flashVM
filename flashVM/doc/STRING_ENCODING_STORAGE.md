# Encoded resource buffers and lazy String indexing

[Русский](STRING_ENCODING_STORAGE.ru.md) · [String](STANDARD_STRING.md) · [Shared file dialog](../../ide/as3/FILE_DIALOG.md) · [UniBus bulk](../../lib/styxrpc/BULK_CONTROL.md)

## Current behavior (0.3074)

The existing counted String representation in [FVM_Value](../include/flashvm/value.h#L26) stores UTF-8/WTF-8 bytes, not a UTF-16 array. The private string descriptor caches the UTF-16 unit count. In AVM1/AVM2 the observable String indexing rules still count UTF-16 units, including individual surrogate halves. This does not require the entire underlying string to be stored or decoded in UTF-16. The large ASCII path in 0.3073 reuses immutable original bytes; byte length equals unit length. The previous non-ASCII and callback paths remain. Array.join copies counted parts in bulk. An arbitrary binary payload is not an ActionScript String; the existing ByteArray/byte buffers should carry it.

AVM2 previously decoded the entire receiver to find the SMD marker. With simple arguments, `charAt`, `indexOf`, `lastIndexOf`, `slice`, `substr`, `substring`, `scalarCount` and `scalarOffset` now read the original bytes. ASCII indices address bytes directly. A bidirectional UTF-8/WTF-8 cursor can return either surrogate unit. The needle and returned slice need their own storage. Scripted coercion retains the snapshot path. The [SMD loader](AVM2_BITMAPDATA_SET_SMD_SKIN_3D.md) takes an offset without a tail copy.

## Deferred architecture and acceptance

- Keep incoming file/resource bytes unchanged. The owner descriptor carries byte length, encoding/format, lifetime and ownership. Encoding may be binary, ASCII, UTF-8, UTF-16 LE/BE, UTF-32 LE/BE or an explicitly supported legacy code page. Binary means no text interpretation. Unknown encodings are reported, not silently transcoded.
- Keep this metadata on the existing buffer/owned storage rather than changing the public [FVM_Value](../include/flashvm/value.h#L26) or JIT layout without a separately versioned ABI proposal. Use existing ByteArray, VFS and transfer ownership primitives. Do not invent a second file service.
- Read file data directly through DisVM's existing VFS and automatically select the independent UniBus bulk channels where appropriate; 64-bit lengths, bounded in-flight memory, progress, cancellation, no application-level hex/text expansion for raw binary.
- Consumers request the needed view: model/image/audio parser uses raw bytes and its format-specific decoding; TextField/editor decodes on display or explicit text access; String operations walk encoded units lazily. Preserve UTF-16-observable compatibility through sparse checkpoints, not an unconditional full decoded array. Unicode code points and grapheme clusters are separate concepts; neither can silently substitute for AS String indices.
- Tests: a 27 MB and larger ASCII SMD path without full text copies, binary input including all 256 byte values, UTF-8 supplementary characters and malformed input, UTF-16 endian/BOM and lone surrogates, UTF-32 supplementary characters, exact file byte round-trip, both VM modes and paired transport, cancellation and ownership. Distinguish source-level length/index compatibility from display and actual storage.

In 0.3074 the paired IDE test opened the 27,691,211-byte `woman-high` through the shared dialog and observed pose changes with independent motion. Full-text assembly from records and automatic assignment of an independent byte stream remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
