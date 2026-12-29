# fvm_graphics_device_clear_reference

[English](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.md) · [Обзор](GRAPHICS_DEPTH.ru.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_clear_reference(FVM_GraphicsDevice *device,
    unsigned int mask, FVM_RasterColor color, double depth, unsigned int stencil);
```

Выбрать COLOR=1, DEPTH=2, STENCIL=4; ноль — проверяемый no-op. Неизвестные биты, выбранная глубина вне [0,1] или NaN, выбранный stencil больше 255 отклоняются до изменения. Выбранная отсутствующая D24S8 даёт [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Сначала очистить выбранный цвет через провайдер; только при успехе записать выбранные вспомогательные каналы. Остальные, front и present_id прежние. Маски состояния draw не действуют.

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — очистка half на CPU нормирует байты, снимок с насыщением до RGBA8. Размеры точного чтения half и D24S8 независимы.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
