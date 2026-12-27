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
- kind: FVM_GRAPHICS_BUFFER_VERTEX_F32 (packed IEEE binary32) or FVM_GRAPHICS_BUFFER_INDEX_U16 (packed unsigned 16-bit integers); RAW is not accepted here.
- count: positive number of elements (vertices or indices).
- components: 1..64 for vertices, exactly one for indices. Stride is components*4 or 2 bytes respectively.
- out: writable handle, unchanged upon failure. The device owns the allocation; dispose using the existing fvm_graphics_buffer_dispose.

Owner thread only; no recursive call from provider callbacks. Native API independent of SWF profile; AS3 typed-buffer binding is not implemented in this slice.

## Returns

FVM_OK publishes a typed handle. FVM_INVALID_ARGUMENT rejects invalid kinds, counts, pointers, layouts or a product exceeding FVM_GRAPHICS_DEVICE_MAX_BYTES. FVM_OUT_OF_MEMORY denotes budget/resource-limit or allocation failure. FVM_ERROR is possible for a lost device or provider failure; other provider errors propagate.

## Example

```c
FVM_GraphicsHandle vertex;
FVM_Result result = fvm_graphics_buffer_create_typed(device,
    FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 2, &vertex);
```

[Legacy byte buffers](FVM_GRAPHICS_BUFFER_CREATE.md) · [Layout](FVM_GRAPHICS_BUFFER_INFO.md) · [Element upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) · [Implementation](../src/capi/graphics_buffer_typed.c).
