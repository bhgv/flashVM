# fvm_graphics_buffer_create_typed_usage

[Русский](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.ru.md) · [Typed creation](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) ·
[Hint query](FVM_GRAPHICS_BUFFER_USAGE.md) · [AS3 usage](AVM2_CONTEXT3D_BUFFER_USAGE.md)

Create a zero-filled typed geometry buffer with an immutable usage hint
in the device's common resource table. Library: flashvm.

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_create_typed_usage(FVM_GraphicsDevice *device,
    FVM_GraphicsBufferKind kind, size_t count, unsigned int components,
    FVM_GraphicsBufferUsage usage, FVM_GraphicsHandle *out);
```

- device: borrowed, live, owner-thread device.
- kind: vertex F32 or index U16, not RAW.
- count: positive vertices or indices.
- components: 1..64 F32 components per vertex or exactly one U16 per index.
- usage: [`FVM_GRAPHICS_BUFFER_STATIC_DRAW`](../include/flashvm/graphics_buffer.h#L30) (0) or
  [`FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW`](../include/flashvm/graphics_buffer.h#L31) (1). Both permit updates.
- out: writable token, unchanged on failure. Device owns the allocation; use
  [`fvm_graphics_buffer_dispose`](../include/flashvm/graphics_device.h#L160) to release it.

Same byte and resource bounds as [`fvm_graphics_buffer_create_typed`](../include/flashvm/graphics_buffer.h#L56).
That older entry now delegates with STATIC_DRAW. No structure/ABI size
changes for existing public providers. The hint is metadata, not a memory
mapping or flag restricting writes. CPU and ABI-v1 callbacks allocate in
the same manner; future providers may implement an optional policy extension.

Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) when published; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) on invalid
layout, enum, count or output; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) when allocation/budget
fails; other provider errors propagate. Synchronous owner-thread call,
no reentry from the provider. No callback on invalid usage.

```c
FVM_GraphicsHandle vb;
FVM_Result result = fvm_graphics_buffer_create_typed_usage(device,
    FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 2, FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW, &vb);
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
| `fvm_graphics_buffer_create_typed` | function | [include/flashvm/graphics_buffer.h:56](../include/flashvm/graphics_buffer.h#L56) |
| `fvm_graphics_buffer_create_typed_usage` | function | [include/flashvm/graphics_buffer.h:66](../include/flashvm/graphics_buffer.h#L66) |
| `fvm_graphics_buffer_dispose` | function | [include/flashvm/graphics_device.h:160](../include/flashvm/graphics_device.h#L160) |
| `FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW` | enum constant | [include/flashvm/graphics_buffer.h:31](../include/flashvm/graphics_buffer.h#L31) |
| `FVM_GRAPHICS_BUFFER_STATIC_DRAW` | enum constant | [include/flashvm/graphics_buffer.h:30](../include/flashvm/graphics_buffer.h#L30) |
| `FVM_GRAPHICS_BUFFER_VERTEX_F32` | enum constant | [include/flashvm/graphics_buffer.h:21](../include/flashvm/graphics_buffer.h#L21) |
| `FVM_GraphicsBufferKind` | enum | [include/flashvm/graphics_buffer.h:18](../include/flashvm/graphics_buffer.h#L18) |
| `FVM_GraphicsBufferUsage` | enum | [include/flashvm/graphics_buffer.h:28](../include/flashvm/graphics_buffer.h#L28) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
