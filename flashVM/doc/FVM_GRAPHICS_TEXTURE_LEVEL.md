# fvm_graphics_texture_level

[Русский](FVM_GRAPHICS_TEXTURE_LEVEL.ru.md) · [Texture storage](GRAPHICS_TEXTURE.md) · [Tutorial](../examples/embedding/graphics_textures/README.md)

Locate one packed subresource; use it to calculate exact source row and total sizes before an upload. Each face has a separate full allocated mip chain.

## Synopsis

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    FVM_GraphicsTextureLevel *out);
```

Library: flashvm.

## Parameters, ownership and limits

- device: Borrowed owner-thread device.
- handle: Live same-device texture.
- face: Zero-based face index, 0 for 2D; 0..5 for cube. Numeric storage order only.
- mip: Zero-based allocated level. Each next dimension is floor-half, clamped to 1.
- out: Exact struct_size; receives width/height in pixels, offset, row_bytes and bytes in byte units. No native pointer.

Owner thread only; do not reenter from provider callbacks. No asynchronous operation, GPU texture object or network wait. Logical payload budget is shared with surfaces and buffers.

## Returns

[`FVM_OK`](../include/flashvm/flashvm.h#L44) copies layout. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects wrong token, output, face or mip without modifying output.

## Example

```c
FVM_GraphicsTextureLevel level;
level.struct_size = sizeof(level);
fvm_graphics_texture_level(device, cube, 5, 1, &level);
```

[Implementation](../src/capi/graphics_texture.c) · [Device ABI](GRAPHICS_DEVICE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:80](../include/flashvm/graphics_texture.h#L80) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureLevel` | struct | [include/flashvm/graphics_texture.h:44](../include/flashvm/graphics_texture.h#L44) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
