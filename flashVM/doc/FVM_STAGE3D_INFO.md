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
- index: zero for the current single-plane implementation; all other values are invalid.
- out: writable structure initialized with struct_size equal to sizeof(*out). On success, receives width/height in pixels (zero until configured), logical used bytes, buffer count, loss flag, and present serial. No ownership transfer.

The call creates neither a Stage nor a context and never dispatches ActionScript. Device state may change at the next owner call; do not cache it as an authorization or device identity.

## Returns

- FVM_OK: current snapshot copied.
- FVM_NOT_FOUND: no live context (before creation, disposal or replacement).
- FVM_INVALID_ARGUMENT: invalid context, index, output, size or forbidden lifecycle phase. Output remains unchanged on error.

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
