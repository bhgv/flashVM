# fvm_graphics_device_destroy

[Русский](FVM_GRAPHICS_DEVICE_DESTROY.ru.md) · [Device and provider](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md)

Release buffers, surfaces, provider context and ownership.

## Synopsis

```c
#include <flashvm/graphics_device.h>
void fvm_graphics_device_destroy(FVM_GraphicsDevice *device);
```

Library: flashvm.

## Parameters, ownership and limits

device: retained owner-thread device or null. Calls lose if not already lost, then dispose once. No retained handles may be used after destruction.

Call only on the owner thread, never recursively from provider callbacks. Available in native FlashVM builds, independent of historical SWF version; see the partial [Stage3D binding](AVM2_STAGE3D.md) for the actual guest subset.

## Returns and errors

No result; synchronous provider cleanup may block.

[Declaration](../include/flashvm/graphics_device.h#L116).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_destroy` | function | [include/flashvm/graphics_device.h:116](../include/flashvm/graphics_device.h#L116) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
<!-- source-links:end -->
