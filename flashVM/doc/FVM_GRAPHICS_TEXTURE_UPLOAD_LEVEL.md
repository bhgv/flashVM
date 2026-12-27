# fvm_graphics_texture_upload_level

[Русский](FVM_GRAPHICS_TEXTURE_UPLOAD_LEVEL.ru.md) · [Texture storage](GRAPHICS_TEXTURE.md) · [Tutorial](../examples/embedding/graphics_textures/README.md)

Replace a single entire mip/face with a synchronous snapshot of RGBA8 rows. Inter-row padding is not retained. All validation happens before the provider upload.

## Synopsis

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_upload_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    const void *pixels, size_t stride, size_t bytes);
```

Library: flashvm.

## Parameters, ownership and limits

- device, handle: Borrowed live owner-thread device and its texture token.
- face, mip: Zero-based allocated face and mip.
- pixels: Non-null borrowed input pointer, straight-alpha RGBA8, top row first. Caller retains input.
- stride: Source row distance in bytes, at least packed row_bytes.
- bytes: Exact readable source extent (height-1)*stride+row_bytes; no trailing padding required.

Owner thread only; do not reenter from provider callbacks. No asynchronous operation, GPU texture object or network wait. Logical payload budget is shared with surfaces and buffers.

## Returns

[`FVM_OK`](../include/flashvm/flashvm.h#L44) copies all rows before return using one provider upload. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid ownership, layout, pointers, overflow or length. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) if temporary packing fails. Provider failure propagates without changing prior payload under the ABI contract.

## Example

```c
const unsigned char pixel[4] = {23, 45, 67, 255};
fvm_graphics_texture_upload_level(device, cube, 5, 1, pixel, 4, sizeof(pixel));
```

[Implementation](../src/capi/graphics_texture.c) · [Device ABI](GRAPHICS_DEVICE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload_level` | function | [include/flashvm/graphics_texture.h:93](../include/flashvm/graphics_texture.h#L93) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
