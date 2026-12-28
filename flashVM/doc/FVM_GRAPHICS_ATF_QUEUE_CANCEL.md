# fvm_graphics_atf_queue_cancel

[Русский](FVM_GRAPHICS_ATF_QUEUE_CANCEL.ru.md) · [ATF](GRAPHICS_ATF.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Suppress any later completion for a submitted ticket.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_cancel(FVM_GraphicsAtfQueue *queue,
    unsigned long ticket);
```

| Parameter | Meaning |
|---|---|
| queue | Live serialized owner queue. |
| ticket | Nonzero ID returned by submit on this queue, not another queue. |

OK suppresses the result, regardless of whether the worker has started or finished. A pending or completed job is removed immediately. If decoding is running, the worker finishes privately and frees its output; admission capacity stays reserved until cleanup. No forced thread termination, blocking decode wait, device access or callback. NOT_FOUND: unknown, already cancelled or transferred ID. INVALID_ARGUMENT: null queue or zero ticket. Cancellation cannot revoke an already transferred image.

Example: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) · [submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_cancel` | function | [include/flashvm/graphics_atf_queue.h:90](../include/flashvm/graphics_atf_queue.h#L90) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
