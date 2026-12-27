# fvm_graphics_texture_info

[Русский](FVM_GRAPHICS_TEXTURE_INFO.ru.md) · [Texture storage](GRAPHICS_TEXTURE.md) · [Tutorial](../examples/embedding/graphics_textures/README.md)

Copy the immutable topology, base dimensions, allocated face/level counts and total packed bytes without calling the provider.

## Synopsis

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureInfo *out);
```

Library: flashvm.

## Parameters, ownership and limits

- device: Borrowed owner-thread device.
- handle: Live texture token belonging to device.
- out: Set struct_size to sizeof before calling. Width and height in pixels, bytes over all faces and levels. Caller owns the copied metadata, not payload.

Owner thread only; do not reenter from provider callbacks. No asynchronous operation, GPU texture object or network wait. Logical payload budget is shared with surfaces and buffers.

## Returns

[`FVM_OK`](../include/flashvm/flashvm.h#L44) writes metadata. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects bad sizes or pointers, non-texture, foreign, disposed or lost tokens; output is unchanged.

## Example

```c
FVM_GraphicsTextureInfo meta;
meta.struct_size = sizeof(meta);
fvm_graphics_texture_info(device, image, &meta);
```

[Implementation](../src/capi/graphics_texture.c) · [Device ABI](GRAPHICS_DEVICE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:72](../include/flashvm/graphics_texture.h#L72) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureInfo` | struct | [include/flashvm/graphics_texture.h:30](../include/flashvm/graphics_texture.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
