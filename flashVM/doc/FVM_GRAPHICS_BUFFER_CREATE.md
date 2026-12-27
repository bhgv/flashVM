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

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK; FVM_INVALID_ARGUMENT for null/zero; FVM_ERROR when lost/provider violates contract; FVM_OUT_OF_MEMORY for budget/count/allocation; FVM_UNSUPPORTED on token exhaustion; provider status.

[Declaration](../include/flashvm/graphics_device.h#L149).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_create` | function | [include/flashvm/graphics_device.h:149](../include/flashvm/graphics_device.h#L149) |
<!-- source-links:end -->
