# fvm_graphics_buffer_usage

[Русский](FVM_GRAPHICS_BUFFER_USAGE.ru.md) · [Creation with hint](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.md) ·
[Geometry layout](FVM_GRAPHICS_BUFFER_INFO.md)

Read the immutable use hint of a live typed geometry token. Library: flashvm.

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_usage(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsBufferUsage *out);
```

device is a borrowed live device on its owner thread. handle must identify
its live typed vertex or index storage. out is a writable enum pointer.
Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) and copies STATIC_DRAW or DYNAMIC_DRAW; returns
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for null output, missing, foreign, disposed,
lost or non-typed handles, without changing out.
No callback, allocation or borrowing of provider memory.

```c
FVM_GraphicsBufferUsage usage;
FVM_Result result = fvm_graphics_buffer_usage(device, vertex, &usage);
```

[Implementation](../src/capi/graphics_buffer_typed.c) ·
[Native regression](../tests/graphics_buffer_typed_fixture.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_usage` | function | [include/flashvm/graphics_buffer.h:75](../include/flashvm/graphics_buffer.h#L75) |
| `FVM_GraphicsBufferUsage` | enum | [include/flashvm/graphics_buffer.h:28](../include/flashvm/graphics_buffer.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
