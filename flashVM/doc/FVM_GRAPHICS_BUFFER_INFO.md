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

FVM_OK copies the layout. FVM_INVALID_ARGUMENT for a null/wrong-size output, foreign/disposed handle or lost device. Output remains unchanged on error. No provider callback or allocation.

## Example

```c
FVM_GraphicsBufferInfo layout;
FVM_Result result;
layout.struct_size = sizeof(layout);
result = fvm_graphics_buffer_info(device, vertex, &layout);
```

[Legacy byte buffers](FVM_GRAPHICS_BUFFER_CREATE.md) · [Layout](FVM_GRAPHICS_BUFFER_INFO.md) · [Element upload](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) · [Implementation](../src/capi/graphics_buffer_typed.c).
