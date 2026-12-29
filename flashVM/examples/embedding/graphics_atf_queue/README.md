# Decode an ATF texture in a background worker

[Русский](README.ru.md) · [ATF guide](../../../doc/GRAPHICS_ATF.md) · [Source](main.c)

Use a worker for CPU decoding without passing the VM, a guest ByteArray or a graphics device to another thread. This example constructs an original legacy 2×2 BC1 texture, allocates a one-job queue with exactly 27+16 bytes of payload budget, submits the prefix and immediately clears the original. The worker has its own copy. The owner polls until a result is available, checks the returned ticket and codec result, then destroys the queue. The transferred image remains valid. Create a CPU graphics device and exact one-level texture on the owner thread, publish the image, read and verify all four pixels. All error paths join the worker and release device/image.

From repository root (Linux with GCC and POSIX threads):

```sh
gcc -std=c90 -IflashVM/include -IflashVM/ports -pthread \
    flashVM/examples/embedding/graphics_atf_queue/main.c \
    flashVM/src/capi/graphics_async/atf_queue.c \
    flashVM/ports/linux/thread.c flashVM/ports/linux/channel_sync.c \
    flashVM/src/capi/graphics*.c flashVM/src/capi/agal*.c -lm -o /tmp/fvm-atf-queue
/tmp/fvm-atf-queue
```

Expected: `ATF queue: 4 pixels 255 0 0 255`. CMake discovers this example with FVM_BUILD_EXAMPLES. In a GUI, poll from the existing event loop instead of the console's short internal port sleep. On timeout, teardown waits for any active decode. There are no callbacks on the worker, no GPU access until owner publication, no guest events or async GPU transfer.

| API | Responsibilities |
|---|---|
| [fvm_graphics_atf_queue_create](../../../doc/FVM_GRAPHICS_ATF_QUEUE_CREATE.md) | Create one persistent thread with fixed count and byte limits; own its queue. |
| [fvm_graphics_atf_queue_submit](../../../doc/FVM_GRAPHICS_ATF_QUEUE_SUBMIT.md) | Probe/copy the prefix and return correlation ticket, without waiting for decode. |
| [fvm_graphics_atf_queue_poll](../../../doc/FVM_GRAPHICS_ATF_QUEUE_POLL.md) | Nonwaiting result collection, transfer image ownership only on success. |
| [fvm_graphics_atf_queue_cancel](../../../doc/FVM_GRAPHICS_ATF_QUEUE_CANCEL.md) | Optional cancellation by uncollected ticket, no event afterwards; running codec finishes privately. |
| [fvm_graphics_atf_queue_destroy](../../../doc/FVM_GRAPHICS_ATF_QUEUE_DESTROY.md) | Discard uncollected work and join even on failure. |
| [fvm_graphics_device_config_init](../../../doc/FVM_GRAPHICS_DEVICE_CONFIG_INIT.md) | Initialize owner device settings. |
| [fvm_graphics_device_create_cpu](../../../doc/FVM_GRAPHICS_DEVICE_CREATE_CPU.md) | Create owned reference device. |
| [fvm_graphics_texture_create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.md) | Create device-local texture storage. |
| [fvm_graphics_texture_upload_atf_image](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md) | Borrow image and atomically publish on owner, here without scratch. |
| [fvm_graphics_texture_read](../../../doc/FVM_GRAPHICS_TEXTURE_READ.md) | Copy exact RGBA bytes back into caller storage. |
| [fvm_graphics_device_destroy](../../../doc/FVM_GRAPHICS_DEVICE_DESTROY.md) | Release the owned device and textures. |
| [fvm_graphics_atf_image_destroy](../../../doc/FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) | Release transferred CPU image independently. |

The [queue test](../../../tests/graphics_atf_queue.c) also checks failed decode, caps, cancellation and repeated FIFO reuse.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_image_destroy` | function | [include/flashvm/graphics_atf.h:120](../../../include/flashvm/graphics_atf.h#L120) |
| `fvm_graphics_atf_queue_cancel` | function | [include/flashvm/graphics_atf_queue.h:90](../../../include/flashvm/graphics_atf_queue.h#L90) |
| `fvm_graphics_atf_queue_create` | function | [include/flashvm/graphics_atf_queue.h:45](../../../include/flashvm/graphics_atf_queue.h#L45) |
| `fvm_graphics_atf_queue_destroy` | function | [include/flashvm/graphics_atf_queue.h:102](../../../include/flashvm/graphics_atf_queue.h#L102) |
| `fvm_graphics_atf_queue_poll` | function | [include/flashvm/graphics_atf_queue.h:76](../../../include/flashvm/graphics_atf_queue.h#L76) |
| `fvm_graphics_atf_queue_submit` | function | [include/flashvm/graphics_atf_queue.h:62](../../../include/flashvm/graphics_atf_queue.h#L62) |
| `fvm_graphics_device_config_init` | function | [include/flashvm/graphics_device.h:115](../../../include/flashvm/graphics_device.h#L115) |
| `fvm_graphics_device_create_cpu` | function | [include/flashvm/graphics_device.h:130](../../../include/flashvm/graphics_device.h#L130) |
| `fvm_graphics_device_destroy` | function | [include/flashvm/graphics_device.h:136](../../../include/flashvm/graphics_device.h#L136) |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../../../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_read` | function | [include/flashvm/graphics_texture.h:143](../../../include/flashvm/graphics_texture.h#L143) |
| `fvm_graphics_texture_upload_atf_image` | function | [include/flashvm/graphics_atf.h:134](../../../include/flashvm/graphics_atf.h#L134) |
<!-- source-links:end -->
