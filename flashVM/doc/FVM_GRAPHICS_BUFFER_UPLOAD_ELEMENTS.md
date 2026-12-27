# fvm_graphics_buffer_upload_elements

[Русский](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) · [Graphics device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

Copy whole vertices or indices to a bounded typed-buffer range.

## Synopsis

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_upload_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, const void *data, size_t bytes);
```

Library: flashvm.

## Parameters, ownership and limits

- device: borrowed live owner-thread device.
- handle: live typed buffer on this device. Legacy RAW buffers are rejected.
- start: destination element index; start may equal element count only for an empty range.
- count: number of whole vertices or indices. Must not exceed the destination remainder.
- data: borrowed packed little-endian bytes (IEEE binary32 or uint16), starting at source element zero. Null is allowed only for zero bytes.
- bytes: exact count*stride, not capacity. All validation happens before the provider call. The provider copies before return; source storage may then be changed or released.

Owner thread only; no recursive call from provider callbacks. Native API independent of SWF profile; AS3 typed-buffer binding is not implemented in this slice.

## Returns

[FVM_OK](../include/flashvm/flashvm.h#L44) after a successful copy (including an empty range). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for foreign/disposed/raw tokens, lost devices, bad ranges, size mismatch, or null nonempty source. Provider failures preserve prior bytes by the existing ABI. No interpretation of the coordinates, indices or shader data takes place.

## Example

```c
const unsigned char xy[8] = {0, 0, 128, 63, 0, 0, 0, 192};
FVM_Result result = fvm_graphics_buffer_upload_elements(device,
    vertex, 1, 1, xy, sizeof(xy));
```

[Legacy byte buffers](FVM_GRAPHICS_BUFFER_CREATE.md) · [Layout](FVM_GRAPHICS_BUFFER_INFO.md) · [Element upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) · [Implementation](../src/capi/graphics_buffer_typed.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_upload_elements` | function | [include/flashvm/graphics_buffer.h:69](../include/flashvm/graphics_buffer.h#L69) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:38](../src/capi/graphics_device_internal.h#L38) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
