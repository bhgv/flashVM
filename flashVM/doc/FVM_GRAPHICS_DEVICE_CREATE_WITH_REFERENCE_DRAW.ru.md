# fvm_graphics_device_create_with_reference_draw

[English](FVM_GRAPHICS_DEVICE_CREATE_WITH_REFERENCE_DRAW.md) · [Обзор](GRAPHICS_DRAW.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_draw.h>
FVM_Result fvm_graphics_device_create_with_reference_draw(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    const FVM_GraphicsReferenceDrawBackend *draw, void *state, FVM_GraphicsDevice **out);
```

Создать устройство с существующим [договором геометрии](FVM_GRAPHICS_DEVICE_CREATE_WITH_GEOMETRY.ru.md)
и дополнительной таблицей эталонной поверхности. У `draw` обязательны точный
struct_size, [FVM_GRAPHICS_REFERENCE_DRAW_ABI](../include/flashvm/graphics_draw.h#L14), read_back и replace_back.
Оба получают ровно width * height * 4 байт RGBA8 с прямой альфой, строки
сверху. read_back копирует в заимствованную память и при ошибке сохраняет её;
replace_back атомарно заменяет back и сохраняет его при ошибке.
Не выполняют present и не входят повторно в устройство/VM. Таблицы копируются;
владение state передаётся только при [FVM_OK](../include/flashvm/flashvm.h#L44). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — несовместимая
таблица; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — отказ выделения. При отказе out и владение прежние.
Расширение pipeline необязательно. CPU включает эту таблицу через
[create_cpu](FVM_GRAPHICS_DEVICE_CREATE_CPU.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_reference_draw` | function | [include/flashvm/graphics_draw.h:43](../include/flashvm/graphics_draw.h#L43) |
| `FVM_GRAPHICS_REFERENCE_DRAW_ABI` | macro / define | [include/flashvm/graphics_draw.h:14](../include/flashvm/graphics_draw.h#L14) |
| `FVM_GraphicsBackend` | struct | [include/flashvm/graphics_device.h:74](../include/flashvm/graphics_device.h#L74) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:58](../src/capi/graphics_device_internal.h#L58) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_GraphicsGeometryBackend` | struct | [include/flashvm/graphics_vertex.h:25](../include/flashvm/graphics_vertex.h#L25) |
| `FVM_GraphicsPipelineBackend` | struct | [include/flashvm/graphics_device.h:333](../include/flashvm/graphics_device.h#L333) |
| `FVM_GraphicsReferenceDrawBackend` | struct | [include/flashvm/graphics_draw.h:28](../include/flashvm/graphics_draw.h#L28) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
