# fvm_graphics_device_set_stencil_actions

[English](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.md) · [Модель stencil](GRAPHICS_STENCIL.ru.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail);
```

Синхронно в потоке владельца для настроенной эталонной D24S8.
faces — FRONT, BACK или FRONT_AND_BACK (не NONE). compare — одно из восьми
сравнений. Каждое действие — одно из восьми действий stencil, копируется.
Другая грань, reference/маски и состояние цвета/глубины сохраняются.
Нет выделения или callback провайдера; при отказе состояние неизменно.
OK при успехе, INVALID_ARGUMENT при неверном селекторе/null, ERROR для
lost/ненастроенного устройства, UNSUPPORTED без D24S8.
См. [reference и маски](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:37](../include/flashvm/graphics_stencil.h#L37) |
| `FVM_GraphicsCompare` | enum | [include/flashvm/graphics_device.h:270](../include/flashvm/graphics_device.h#L270) |
| `FVM_GraphicsCull` | enum | [include/flashvm/graphics_device.h:254](../include/flashvm/graphics_device.h#L254) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_GraphicsStencilAction` | enum | [include/flashvm/graphics_stencil.h:14](../include/flashvm/graphics_stencil.h#L14) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
