# fvm_graphics_device_create_cpu

[Русский](FVM_GRAPHICS_DEVICE_CREATE_CPU.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Create the deterministic memory-only reference device.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_create_cpu(const FVM_GraphicsDeviceConfig *config, FVM_GraphicsDevice **out);
```

Library: flashvm.

## Parameters, ownership and limits

config: exact-size limits. out: writable device pointer, unchanged on failure. No OS, GL or OpenCL dependency.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK, FVM_INVALID_ARGUMENT, FVM_OUT_OF_MEMORY.

[Declaration](../include/flashvm/graphics_device.h#L110).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_cpu` | function | [include/flashvm/graphics_device.h:110](../include/flashvm/graphics_device.h#L110) |
<!-- source-links:end -->
