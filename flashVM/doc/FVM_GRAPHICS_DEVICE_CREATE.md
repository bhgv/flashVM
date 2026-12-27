# fvm_graphics_device_create

[Русский](FVM_GRAPHICS_DEVICE_CREATE.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Create an owner-thread graphics device with a native provider.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_create(const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend, void *state, FVM_GraphicsDevice **out);
```

Library: flashvm.

## Parameters, ownership and limits

config: exact-size limits. backend: ABI v1, all callbacks required, copied. state: opaque native provider state, ownership transfers only on success. out: writable device pointer; unchanged on failure.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK, FVM_INVALID_ARGUMENT for malformed inputs, FVM_OUT_OF_MEMORY for table allocation failure. No provider callback during creation.

[Declaration](../include/flashvm/graphics_device.h#L104).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create` | function | [include/flashvm/graphics_device.h:104](../include/flashvm/graphics_device.h#L104) |
<!-- source-links:end -->
