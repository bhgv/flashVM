# fvm_graphics_texture_create

[Русский](FVM_GRAPHICS_TEXTURE_CREATE.ru.md) · [Texture storage](GRAPHICS_TEXTURE.md) · [Tutorial](../examples/embedding/graphics_textures/README.md)

Allocate a zero-filled, immutable RGBA8 texture layout over the common device registry. All faces and levels share one owned token.

## Synopsis

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device,
    FVM_GraphicsTextureKind kind, unsigned int width, unsigned int height,
    unsigned int levels, FVM_GraphicsHandle *out);
```

Library: flashvm.

## Parameters, ownership and limits

- device: Borrowed, live owner-thread device.
- kind: [`FVM_GRAPHICS_TEXTURE_2D`](../include/flashvm/graphics_texture.h#L23) (one face) or [`FVM_GRAPHICS_TEXTURE_CUBE`](../include/flashvm/graphics_texture.h#L24) (six equal square faces).
- width, height: Positive base dimensions in pixels, each at most [`FVM_GRAPHICS_DEVICE_MAX_DIM`](../include/flashvm/graphics_device.h#L14). Cube requires equal dimensions.
- levels: Positive number of allocated mip levels, including level zero; no more than the chain ending at 1x1.
- out: Writable handle, unchanged on failure. Device owns all storage until disposal/loss.

Owner thread only; do not reenter from provider callbacks. No asynchronous operation, GPU texture object or network wait. Logical payload budget is shared with surfaces and buffers.

## Returns

[`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes the token. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid topology, dimensions, levels, pointers or an excessive byte product. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) is resource/budget exhaustion. [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) is possible for a lost device or provider failure; other provider errors propagate.

## Example

```c
FVM_GraphicsHandle image;
FVM_Result result = fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_2D, 3, 2, 2, &image);
```

[Implementation](../src/capi/graphics_texture.c) · [Device ABI](GRAPHICS_DEVICE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_DEVICE_MAX_DIM` | macro / define | [include/flashvm/graphics_device.h:14](../include/flashvm/graphics_device.h#L14) |
| `FVM_GRAPHICS_TEXTURE_2D` | enum constant | [include/flashvm/graphics_texture.h:23](../include/flashvm/graphics_texture.h#L23) |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:63](../include/flashvm/graphics_texture.h#L63) |
| `FVM_GRAPHICS_TEXTURE_CUBE` | enum constant | [include/flashvm/graphics_texture.h:24](../include/flashvm/graphics_texture.h#L24) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureKind` | enum | [include/flashvm/graphics_texture.h:21](../include/flashvm/graphics_texture.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
