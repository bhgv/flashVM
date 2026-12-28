# fvm_graphics_atf_queue_create

[Русский](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) · [ATF](GRAPHICS_ATF.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Create a persistent native CPU worker and its private FIFO.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_create(unsigned int max_jobs,
    size_t max_payload_bytes, FVM_GraphicsAtfQueue **out);
```

| Parameter | Meaning |
|---|---|
| max_jobs | Positive job limit, 1–1024. Counts waiting, active and uncollected results, including an active cancelled request until cleanup. |
| max_payload_bytes | Positive aggregate byte limit: exact encoded ATF prefix plus exact decoded RGBA prefix for every outstanding job. Fixed descriptors, thread stack and allocator overhead are excluded. |
| out | Writable destination for the new owned queue. Unchanged on failure. |

OK transfers queue ownership. INVALID_ARGUMENT: null out, zero limits or job limit above 1024. OUT_OF_MEMORY: allocation failed. ERROR: platform mutex/condition or worker could not start. No VM, device or graphics context is required. Start and all later calls are serialized by the owner; the private worker does not call host or guest code. Destroy the queue even if no jobs were submitted.

Example: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.md).

[submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_create` | function | [include/flashvm/graphics_atf_queue.h:45](../include/flashvm/graphics_atf_queue.h#L45) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
