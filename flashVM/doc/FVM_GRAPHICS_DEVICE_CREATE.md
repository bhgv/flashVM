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

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for malformed inputs, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for table allocation failure. No provider callback during creation.

[Declaration](../include/flashvm/graphics_device.h#L104).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create` | function | [include/flashvm/graphics_device.h:104](../include/flashvm/graphics_device.h#L104) |
| `FVM_GraphicsBackend` | struct | [include/flashvm/graphics_device.h:74](../include/flashvm/graphics_device.h#L74) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:30](../src/capi/graphics_device_internal.h#L30) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
