# fvm_stage3d_info

[Русский](FVM_STAGE3D_INFO.ru.md) · [Stage3D architecture](AVM2_STAGE3D.md) · [Tutorial](../examples/actionscript/swf13_stage3d/README.md)

Copy a live Stage3D device's logical state without exposing its native pointer.

## Synopsis

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index, FVM_GraphicsDeviceInfo *out);
```

Library: flashvm.

## Parameters and lifetime

- context: borrowed live VM context, only from the owner thread outside script execution, render callbacks, import and GC.
- index: zero through the current plane count minus one; see [configuration](FVM_STAGE3D_CONFIGURE.md). With zero planes every index is invalid.
- out: writable structure initialized with struct_size equal to sizeof(*out). On success, receives width/height in pixels (zero until configured), logical used bytes, buffer count, loss flag, and present serial. No ownership transfer.

The call creates neither a Stage nor a context and never dispatches ActionScript. Device state may change at the next owner call; do not cache it as an authorization or device identity.

## Returns

- [FVM_OK](../include/flashvm/flashvm.h#L44): current snapshot copied.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): no live context (before creation, disposal or replacement).
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context, index, output, size or forbidden lifecycle phase. Output remains unchanged on error.

## Example

```c
FVM_GraphicsDeviceInfo info;
info.struct_size = sizeof(info);
if (fvm_stage3d_info(context, 0, &info) == FVM_OK && info.width)
{
    /* Inspect dimensions and allocate the readback buffer. */
}
```

[Readback](FVM_STAGE3D_READBACK.md) · [Device information](FVM_GRAPHICS_DEVICE_INFO.md) · [Implementation](../src/capi/stage3d_c.cpp).

[fvm_stage3d_memory](FVM_STAGE3D_MEMORY.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_GraphicsDeviceInfo` | struct | [include/flashvm/graphics_device.h:42](../include/flashvm/graphics_device.h#L42) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_memory` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
<!-- source-links:end -->
