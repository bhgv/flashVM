# fvm_graphics_buffer_info

[Русский](FVM_GRAPHICS_BUFFER_INFO.ru.md) · [Graphics device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

Copy the immutable layout of a live raw or typed graphics buffer.

## Synopsis

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsBufferInfo *out);
```

Library: flashvm.

## Parameters, ownership and limits

- device: borrowed current owner-thread device.
- handle: live token belonging to this device; no pointer from a provider is exposed.
- out: writable exact-size structure, struct_size initialized to sizeof(*out). Contains kind, elements, components, stride in bytes, total bytes. For legacy RAW kind, elements/components/stride are zero; bytes is still meaningful.

Owner thread only; no recursive call from provider callbacks. Native API independent of SWF profile; AS3 typed-buffer binding is not implemented in this slice.

## Returns

[FVM_OK](../include/flashvm/flashvm.h#L44) copies the layout. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for a null/wrong-size output, foreign/disposed handle or lost device. Output remains unchanged on error. No provider callback or allocation.

## Example

```c
FVM_GraphicsBufferInfo layout;
FVM_Result result;
layout.struct_size = sizeof(layout);
result = fvm_graphics_buffer_info(device, vertex, &layout);
```

[Legacy byte buffers](FVM_GRAPHICS_BUFFER_CREATE.md) · [Layout](FVM_GRAPHICS_BUFFER_INFO.md) · [Element upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) · [Implementation](../src/capi/graphics_buffer_typed.c).

[Texture tokens](GRAPHICS_TEXTURE.md) reject this query; use [texture info](FVM_GRAPHICS_TEXTURE_INFO.md) instead.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_info` | function | [include/flashvm/graphics_buffer.h:55](../include/flashvm/graphics_buffer.h#L55) |
| `FVM_GraphicsBufferInfo` | struct | [include/flashvm/graphics_buffer.h:28](../include/flashvm/graphics_buffer.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
