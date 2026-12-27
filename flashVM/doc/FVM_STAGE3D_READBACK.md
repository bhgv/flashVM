# fvm_stage3d_readback

[Русский](FVM_STAGE3D_READBACK.ru.md) · [Stage3D architecture](AVM2_STAGE3D.md) · [Tutorial](../examples/actionscript/swf13_stage3d/README.md)

Copy the current software plane's last presented pixels without exposing the graphics device.

## Synopsis

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index, void *pixels, size_t capacity);
```

Library: flashvm.

## Parameters and lifetime

- context: borrowed live VM context; same owner and lifecycle restrictions as [fvm_stage3d_info](FVM_STAGE3D_INFO.md).
- index: zero (current single plane).
- pixels: non-null writable memory owned by the caller.
- capacity: bytes, at least width*height*4, calculated from the current info. Writes exactly this image as tightly packed top-first RGBA8 with straight alpha.

No pointers are retained. The most recent clear does not change readback before present.
Initially a configured front is transparent. The function neither creates a device nor calls guest code.

## Returns

- FVM_OK: pixels copied.
- FVM_NOT_FOUND: no live context.
- FVM_INVALID_ARGUMENT: invalid arguments, insufficient capacity or forbidden lifecycle phase.
- FVM_ERROR: device not configured or lost.

The destination remains unchanged on failure under the current CPU provider contract.

## Example

For a context previously configured to 4 × 3 pixels:

```c
unsigned char rgba[4 * 3 * 4];
FVM_Result status = fvm_stage3d_readback(context, 0, rgba, sizeof(rgba));
if (status == FVM_OK)
{
    /* rgba[0..3] is the top-left presented pixel. */
}
```

[Native device readback](FVM_GRAPHICS_DEVICE_READBACK.md) · [Implementation](../src/capi/stage3d_c.cpp).
