# fvm_graphics_buffer_create

[Русский](FVM_GRAPHICS_BUFFER_CREATE.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Create a zero-filled native buffer with a non-reused token.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_buffer_create(FVM_GraphicsDevice *device, size_t bytes, FVM_GraphicsHandle *out);
```

Library: flashvm.

## Parameters, ownership and limits

device: active device, no surface required. bytes: positive length within remaining logical budget. out: writable handle, unchanged on failure. No provider handle is exposed.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null/zero; [FVM_ERROR](../include/flashvm/flashvm.h#L45) when lost/provider violates contract; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for budget/count/allocation; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) on token exhaustion; provider status.

[Declaration](../include/flashvm/graphics_device.h#L149).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_buffer_create` | function | [include/flashvm/graphics_device.h:149](../include/flashvm/graphics_device.h#L149) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
