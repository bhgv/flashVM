# fvm_graphics_device_configure_reference_depth

[English](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_DEPTH.md) · [Обзор](GRAPHICS_DEPTH.ru.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_configure_reference_depth(FVM_GraphicsDevice *device,
    unsigned int width, unsigned int height);
```

Настроить две цветовые поверхности и общую D24S8 back. Нужно живое устройство с callback эталонного draw. Положительные размеры в существующих пределах; ещё четыре байта на пиксель к двум RGBA8 входят в бюджет. Глубина 1, stencil 0. Проверка бюджета, выделение, затем callback configure. Любой отказ сохраняет прежние поверхности, бюджет и pipeline. Обычный configure освобождает D24S8.

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_configure_reference_depth` | function | [include/flashvm/graphics_depth.h:27](../include/flashvm/graphics_depth.h#L27) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
