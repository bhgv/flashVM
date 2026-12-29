# fvm_graphics_device_has_reference_depth

[English](FVM_GRAPHICS_DEVICE_HAS_REFERENCE_DEPTH.md) · [Обзор](GRAPHICS_DEPTH.ru.md)

```c
#include <flashvm/graphics_depth.h>
int fvm_graphics_device_has_reference_depth(const FVM_GraphicsDevice *device);
```

Вернуть неноль только для живого устройства с настроенной общей D24S8. Null, ненастроенное, потерянное и обычное цветовое устройство дают ноль. Без callback и передачи владения.

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_has_reference_depth` | function | [include/flashvm/graphics_depth.h:33](../include/flashvm/graphics_depth.h#L33) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
<!-- source-links:end -->
