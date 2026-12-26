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

**Result:** FVM_OK on structural success; FVM_INVALID_ARGUMENT for invalid arguments, incomplete/invalid records or policy limits; FVM_UNSUPPORTED for an unknown/unsupported wire opcode or type (including NOP), or non-eight-bit host bytes; FVM_OUT_OF_MEMORY for allocation failure. On any failure `*out` remains unchanged. No I/O, callbacks or VM/GC roots. Synchronous allocation and bounded scanning only; no shared mutable state.

For a complete working invocation see the [tutorial](../examples/embedding/pbj_records/README.md).
