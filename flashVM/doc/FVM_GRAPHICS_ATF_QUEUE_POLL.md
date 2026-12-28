# fvm_graphics_atf_queue_poll

[Русский](FVM_GRAPHICS_ATF_QUEUE_POLL.ru.md) · [ATF](GRAPHICS_ATF.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Collect the oldest non-cancelled completion on the owner thread.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_poll(FVM_GraphicsAtfQueue *queue,
    FVM_GraphicsAtfCompletion *out);
```

| Parameter | Meaning |
|---|---|
| queue | Live serialized queue. |
| out | Writable completion structure, set struct_size to sizeof(*out). |

OK transfers exactly one result, including a failed decode: check out->ticket and out->result. On decoder success image is an owned immutable image; on decoder failure image is NULL. NOT_FOUND indicates no result yet; INVALID_ARGUMENT means missing queue/output or incorrect struct_size. Non-OK leaves all output fields unchanged. Poll does not wait on a codec; the mutex protects a short list operation. It never publishes to a device or invokes callbacks. Once transferred, image is no longer charged to queue caps and survives queue destruction; the caller must destroy it. Publish on the graphics owner, with a matching live texture.

Example: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) · [submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_poll` | function | [include/flashvm/graphics_atf_queue.h:76](../include/flashvm/graphics_atf_queue.h#L76) |
| `FVM_GraphicsAtfCompletion` | struct | [include/flashvm/graphics_atf_queue.h:20](../include/flashvm/graphics_atf_queue.h#L20) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
