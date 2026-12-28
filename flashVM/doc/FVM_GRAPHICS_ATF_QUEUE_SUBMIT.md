# fvm_graphics_atf_queue_submit

[Русский](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.ru.md) · [ATF](GRAPHICS_ATF.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Validate ATF framing, snapshot the admitted prefix and schedule CPU decoding.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_submit(FVM_GraphicsAtfQueue *queue,
    const void *data, size_t available_bytes, unsigned long *ticket);
```

| Parameter | Meaning |
|---|---|
| queue | Live queue on its serialized owner thread. |
| data | Readable stable bytes beginning at ATF signature, only required until return. |
| available_bytes | Accessible input bytes; trailing bytes outside the declared prefix are ignored and not retained. |
| ticket | Writable output for the unique nonzero queue-local unsigned long. |

OK means accepted, not decoded. Probe can return INVALID_ARGUMENT or UNSUPPORTED; malformed codec endpoints may instead fail later in the completion. OUT_OF_MEMORY means aggregate cap, count cap, size overflow or allocation failure. ERROR if the ticket sequence reaches ULONG_MAX (no wrap/reuse). On rejection no work is admitted and *ticket is unchanged. The owner performs framing and one input copy; does not wait for decode. The worker reserves both input and exact output before starting, even when the frame is small but expands to large RGBA. No device or guest state is retained.

Example: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_submit` | function | [include/flashvm/graphics_atf_queue.h:62](../include/flashvm/graphics_atf_queue.h#L62) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
