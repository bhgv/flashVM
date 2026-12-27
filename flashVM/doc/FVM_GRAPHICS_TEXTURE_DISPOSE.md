# fvm_graphics_texture_dispose

[Русский](FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md) · [Texture storage](GRAPHICS_TEXTURE.md) · [Tutorial](../examples/embedding/graphics_textures/README.md)

Release one live texture, all its faces and levels, and its logical budget. The token can never be reused by this device.

## Synopsis

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle);
```

Library: flashvm.

## Parameters, ownership and limits

- device: Borrowed owner-thread device.
- handle: Live same-device texture token.

Owner thread only; do not reenter from provider callbacks. No asynchronous operation, GPU texture object or network wait. Logical payload budget is shared with surfaces and buffers.

## Returns

[`FVM_OK`](../include/flashvm/flashvm.h#L44) releases storage immediately. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for wrong type, foreign, expired, lost token or null device. Repeated disposal is rejected at this native layer. Device loss/destroy frees remaining resources.

## Example

```c
FVM_Result result = fvm_graphics_texture_dispose(device, image);
```

[Implementation](../src/capi/graphics_texture.c) · [Device ABI](GRAPHICS_DEVICE.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:102](../include/flashvm/graphics_texture.h#L102) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
