# fvm_graphics_buffer_create_typed

[Русский](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) · [Graphics device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_buffers/README.md)

Allocate a zero-filled geometry buffer with immutable element layout.

## Synopsis

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_create_typed(FVM_GraphicsDevice *device,
    FVM_GraphicsBufferKind kind, size_t count, unsigned int components, FVM_GraphicsHandle *out);
```

Library: flashvm.

## Parameters, ownership and limits

- device: borrowed, live owner-thread device.
- kind: [FVM_GRAPHICS_BUFFER_VERTEX_F32](../include/flashvm/graphics_buffer.h#L21) (packed IEEE binary32) or [FVM_GRAPHICS_BUFFER_INDEX_U16](../include/flashvm/graphics_buffer.h#L22) (packed unsigned 16-bit integers); RAW is not accepted here.
- count: positive number of elements (vertices or indices).
- components: 1..64 for vertices, exactly one for indices. Stride is components*4 or 2 bytes respectively.
- out: writable handle, unchanged upon failure. The device owns the allocation; dispose using the existing [fvm_graphics_buffer_dispose](../include/flashvm/graphics_device.h#L187).

Owner thread only; no recursive call from provider callbacks. Native API independent of SWF profile; AS3 typed-buffer binding is described in [Stage3D geometry buffers](AVM2_STAGE3D_BUFFERS.md).

Since 0.2776 the old function delegates with STATIC_DRAW to [explicit usage](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.md). Guest API: [Buffer usage hint](AVM2_CONTEXT3D_BUFFER_USAGE.md).

## Returns

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes a typed handle. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects invalid kinds, counts, pointers, layouts or a product exceeding [FVM_GRAPHICS_DEVICE_MAX_BYTES](../include/flashvm/graphics_device.h#L15). [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) denotes budget/resource-limit or allocation failure. [FVM_ERROR](../include/flashvm/flashvm.h#L45) is possible for a lost device or provider failure; other provider errors propagate.

## Example

```c
FVM_GraphicsHandle vertex;
FVM_Result result = fvm_graphics_buffer_create_typed(device,
    FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 2, &vertex);
```

[Legacy byte buffers](FVM_GRAPHICS_BUFFER_CREATE.md) · [Layout](FVM_GRAPHICS_BUFFER_INFO.md) · [Element upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) · [Implementation](../src/capi/graphics_buffer_typed.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_buffer_create_typed` | function | [include/flashvm/graphics_buffer.h:56](../include/flashvm/graphics_buffer.h#L56) |
| `fvm_graphics_buffer_dispose` | function | [include/flashvm/graphics_device.h:187](../include/flashvm/graphics_device.h#L187) |
| `FVM_GRAPHICS_BUFFER_INDEX_U16` | enum constant | [include/flashvm/graphics_buffer.h:22](../include/flashvm/graphics_buffer.h#L22) |
| `FVM_GRAPHICS_BUFFER_VERTEX_F32` | enum constant | [include/flashvm/graphics_buffer.h:21](../include/flashvm/graphics_buffer.h#L21) |
| `FVM_GRAPHICS_DEVICE_MAX_BYTES` | macro / define | [include/flashvm/graphics_device.h:15](../include/flashvm/graphics_device.h#L15) |
| `FVM_GraphicsBufferKind` | enum | [include/flashvm/graphics_buffer.h:18](../include/flashvm/graphics_buffer.h#L18) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
