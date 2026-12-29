# fvm_stage3d_memory

[Русский](FVM_STAGE3D_MEMORY.ru.md) · [fvm_graphics_device_memory](FVM_GRAPHICS_DEVICE_MEMORY.md) · [fvm_stage3d_info](FVM_STAGE3D_INFO.md) · [FP21](SWF32_SUBSET.md#targets)

```c
#include "flashvm/stage3d.h"

FVM_Result fvm_stage3d_memory(FVM_Context *context, unsigned int index, FVM_GraphicsMemory *out);
```

Read an owner-thread snapshot of a borrowed context's live Stage3D device.
The zero-based index must be below the configured plane count. Call outside
guest execution, loading, GC and teardown. An inactive valid plane returns
[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Query each plane separately to distinguish generations.

Link FlashVM. Initialize `out->struct_size` to the exact structure size.
On [`FVM_OK`](../include/flashvm/flashvm.h#L44) the caller owns a value copy. All figures are bytes. `limit`
is the budget, `used` is the sum of raw, vertex and index buffers, all
texture faces and mip levels, program storage, front/back surfaces, sample
colors, depth/stencil and temporary target colors and depth. Uncharged
allocator overhead, private driver copies, handles and transient scratch
are excluded. No hardware VRAM measurement is implied.

Invalid arguments return [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). A mismatch with the
device ledger returns [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Failures preserve the output. This
synchronous call scans the bounded storage table without allocation,
provider calls, I/O or waiting.

```c
FVM_Result current_usage(FVM_Context *context, unsigned int index, unsigned long *bytes)
{
    FVM_GraphicsMemory state;
    FVM_Result status;
    if (!bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    state.struct_size = sizeof(state);
    status = fvm_stage3d_memory(context, index, &state);
    if (status == FVM_OK)
    {
        *bytes = state.used;
    }
    return status;
}
```

[graphics_memory.c](../tests/graphics_memory.c) · [avm2_stage3d_zoom.cpp](../tests/avm2_stage3d_zoom.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_memory` | function | [include/flashvm/graphics_device.h:148](../include/flashvm/graphics_device.h#L148) |
| `FVM_GraphicsMemory` | struct | [include/flashvm/graphics_device.h:56](../include/flashvm/graphics_device.h#L56) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_memory` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
<!-- source-links:end -->
