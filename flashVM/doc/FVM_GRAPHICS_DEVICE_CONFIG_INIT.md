# fvm_graphics_device_config_init

[Русский](FVM_GRAPHICS_DEVICE_CONFIG_INIT.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Initialize the device limits before creation.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_config_init(FVM_GraphicsDeviceConfig *config);
```

Library: flashvm.

## Parameters, ownership and limits

config: writable structure. Sets exact size, byte_limit=32 MiB, buffer_limit=256; override these positive bounded limits after success.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; Stage3D binding is not implemented yet.

## Returns and errors

FVM_OK; FVM_INVALID_ARGUMENT for null.

[Declaration](../include/flashvm/graphics_device.h#L95).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_config_init` | function | [include/flashvm/graphics_device.h:95](../include/flashvm/graphics_device.h#L95) |
<!-- source-links:end -->
