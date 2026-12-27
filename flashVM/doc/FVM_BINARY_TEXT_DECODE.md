# fvm_binary_text_decode

[Русский](FVM_BINARY_TEXT_DECODE.ru.md) · [Concept](BINARY_TEXT.md) · [Tutorial](../examples/embedding/binary_text/README.md)

## Synopsis

```c
#include "flashvm/binary_text.h"

FVM_Result fvm_binary_text_decode(FVM_BinaryTextFormat format,
    const char *input, size_t text_bytes, void *output,
    size_t output_capacity, size_t *written);
```

Link to FlashVM or the standalone C90 [implementation](../src/capi/binary_text.c).

## Parameters and result

| Parameter | Contract |
| --- | --- |
| format | [FVM_BINARY_TEXT_BASE64](../include/flashvm/binary_text.h#L18) or [FVM_BINARY_TEXT_HEX](../include/flashvm/binary_text.h#L19). No default. |
| input | Borrowed stable ASCII text. NULL only for zero length. No terminator needed. |
| text_bytes | Exact byte count; embedded NUL is not accepted. |
| output | Caller-owned writable binary buffer; NULL with zero capacity to validate and query size. |
| output_capacity | Writable binary bytes. Must reach decoded length except for query. |
| written | Non-NULL size_t pointer owned by caller; exact decoded byte count on success, unchanged on error. |

Input, output and written do not overlap. Supply valid storage for all
indicated lengths. Base64 requires length divisible by four; only final
padding is allowed, with zero unused bits. Hex requires an even length and
accepts uppercase and lowercase digits. Whitespace, alternate alphabets and
malformed text are rejected. Zero length is valid.

[FVM_OK](../include/flashvm/flashvm.h#L44) means success. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) means invalid format, NULL
arguments, malformed input or insufficient capacity. The entire input is
checked before writing anything, including for a size query. On failure
neither output nor written changes. No allocation, callback, context,
thread affinity or I/O. Decoded binary may contain zero bytes, so it
must be used with its returned count.

See also [fvm_binary_text_encode](FVM_BINARY_TEXT_ENCODE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_BINARY_TEXT_BASE64` | enum constant | [include/flashvm/binary_text.h:18](../include/flashvm/binary_text.h#L18) |
| `fvm_binary_text_decode` | function | [include/flashvm/binary_text.h:56](../include/flashvm/binary_text.h#L56) |
| `fvm_binary_text_encode` | function | [include/flashvm/binary_text.h:37](../include/flashvm/binary_text.h#L37) |
| `FVM_BINARY_TEXT_HEX` | enum constant | [include/flashvm/binary_text.h:19](../include/flashvm/binary_text.h#L19) |
| `FVM_BinaryTextFormat` | enum | [include/flashvm/binary_text.h:16](../include/flashvm/binary_text.h#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
