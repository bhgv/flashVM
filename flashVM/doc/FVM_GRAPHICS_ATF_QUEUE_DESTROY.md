# fvm_graphics_atf_queue_destroy

[Русский](FVM_GRAPHICS_ATF_QUEUE_DESTROY.ru.md) · [ATF](GRAPHICS_ATF.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Stop the worker, discard outstanding work and release the owned queue.

```c
#include <flashvm/graphics_atf_queue.h>
void fvm_graphics_atf_queue_destroy(FVM_GraphicsAtfQueue *queue);
```

| Parameter | Meaning |
|---|---|
| queue | Owned live queue, or NULL for no operation. |

Returns no value. Stops taking new pending jobs, joins the worker, discards unread results and frees synchronization and request storage. May block until the one already active decode completes; do not call from a latency-sensitive event handler unless that wait is acceptable. No guest callbacks or device access. All previous queue calls must have returned; after destruction the pointer is invalid. Images already collected remain the caller’s responsibility.

Example: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) · [submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_destroy` | function | [include/flashvm/graphics_atf_queue.h:102](../include/flashvm/graphics_atf_queue.h#L102) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
<!-- source-links:end -->
