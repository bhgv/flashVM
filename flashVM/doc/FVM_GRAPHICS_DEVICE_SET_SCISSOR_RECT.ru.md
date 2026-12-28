# fvm_graphics_device_set_scissor_rect

[English](FVM_GRAPHICS_DEVICE_SET_SCISSOR_RECT.md) · [Состояние pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_scissor_rect(FVM_GraphicsDevice *device,
    int enabled, double x, double y, double width, double height);
```

Изменить только scissor живого настроенного устройства. enabled=0 отключает
scissor и игнорирует координаты. enabled=1 требует конечные входы.
Положительные размеры округляют начало вниз, конец вверх, пересекают с
backbuffer до целочисленного приведения. Пустые, отрицательные размеры или
отсутствие пересечения дают включённый нулевой прямоугольник без проб.
Чрезмерный конечный конец насыщается безопасно. Иной enabled, NaN или
бесконечность дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Провайдер вправе явно отклонить
неподдерживаемый пустой scissor; всё прежнее состояние сохраняется.
Размер исходной таблицы pipeline и договор callback не изменены.

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_scissor_rect` | function | [include/flashvm/graphics_device.h:397](../include/flashvm/graphics_device.h#L397) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
