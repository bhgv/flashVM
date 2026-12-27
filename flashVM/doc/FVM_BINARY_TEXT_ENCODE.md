# fvm_binary_text_encode

[Русский](FVM_BINARY_TEXT_ENCODE.ru.md) · [Concept](BINARY_TEXT.md) · [Tutorial](../examples/embedding/binary_text/README.md)

## Synopsis

```c
#include "flashvm/binary_text.h"

FVM_Result fvm_binary_text_encode(FVM_BinaryTextFormat format,
    const void *input, size_t input_bytes, char *output,
    size_t output_capacity, size_t *written);
```

Link to FlashVM or compile the standalone C90 implementation
[`binary_text.c`](../src/capi/binary_text.c).

## Parameters and result

| Parameter | Contract |
| --- | --- |
| format | [FVM_BINARY_TEXT_BASE64](../include/flashvm/binary_text.h#L18) (RFC 4648 padded) or [FVM_BINARY_TEXT_HEX](../include/flashvm/binary_text.h#L19) (uppercase). No default. |
| input | Borrowed stable binary data; NULL only if input_bytes is zero. |
| input_bytes | Byte count, not a string length inferred by the codec. |
| output | Caller-owned writable character buffer; NULL with zero capacity to query the exact size. |
| output_capacity | Writable bytes, including only encoded text; no NUL is appended. |
| written | Non-NULL pointer to caller-owned size_t; set to exact character count on success, unchanged on failure. |

All buffers and written must be mutually disjoint. Callers must provide valid
storage of indicated sizes. [FVM_OK](../include/flashvm/flashvm.h#L44) reports success, including an empty result.
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) reports unsupported format, invalid NULL arguments,
size arithmetic overflow or insufficient output capacity; no output byte
or written value is modified. No hidden allocation, callback, context,
thread affinity or I/O.

For a query, pass NULL/0 to output/capacity, check the reported size
against the host budget, then provide that much storage. Allocate one extra
byte and append NUL yourself only if a C string is required.

See also [fvm_binary_text_decode](FVM_BINARY_TEXT_DECODE.md).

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
