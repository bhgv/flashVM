# fvm_pbj_open

[Русский](FVM_PBJ_OPEN.ru.md) · [PBJ decoder](PBJ_RECORDS.md)

Header: [flashvm/pbj.h](../include/flashvm/pbj.h). Library: flashvm. C90 / C++98; since 0.2584.

```c
FVM_Result fvm_pbj_open(const unsigned char *data, size_t size,
                       FVM_Pbj **out, size_t *error_offset);
```

Make an owned immutable copy of a nonempty PBJ byte stream and construct its record directory. Use before any shader semantic pass; this is not execution or shader validation.

| Parameter | Meaning |
| --- | --- |
| data | Borrowed contiguous bytes; valid and unchanged until return. Non-NULL. |
| size | Byte count, 1–1,048,576. |
| out | Required writable pointer to caller-owned handle storage. On success receives one new owned program; release it with [fvm_pbj_close](FVM_PBJ_CLOSE.md). If replacing an earlier handle, retain and free that handle separately. |
| error_offset | Optional writable byte offset, separate from out/input. On invalid input or unsupported wire record receives the record start, end of stream for unclosed IF, or first unresolved sample; zero on invalid call arguments. Unchanged on success, allocation failure or unsupported host byte width. |

**Result:** [FVM_OK](../include/flashvm/flashvm.h#L44) on structural success; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid arguments, incomplete/invalid records or policy limits; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) for an unknown/unsupported wire opcode or type (including NOP), or non-eight-bit host bytes; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for allocation failure. On any failure `*out` remains unchanged. No I/O, callbacks or VM/GC roots. Synchronous allocation and bounded scanning only; no shared mutable state.

For a complete working invocation see the [tutorial](../examples/embedding/pbj_records/README.md).

For a precise distinction between EOF and other rejected input, use [fvm_pbj_open_diagnostic](FVM_PBJ_OPEN_DIAGNOSTIC.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Pbj` | struct | [src/capi/pbj_private.h:25](../src/capi/pbj_private.h#L25) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../include/flashvm/pbj.h#L134) |
| `fvm_pbj_open` | function | [include/flashvm/pbj.h:70](../include/flashvm/pbj.h#L70) |
| `fvm_pbj_open_diagnostic` | function | [include/flashvm/pbj.h:88](../include/flashvm/pbj.h#L88) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
