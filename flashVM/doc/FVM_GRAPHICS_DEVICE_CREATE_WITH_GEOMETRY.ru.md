# fvm_graphics_device_create_with_geometry

[English](FVM_GRAPHICS_DEVICE_CREATE_WITH_GEOMETRY.md) · [Geometry](GRAPHICS_VERTEX.ru.md) · [Tutorial](../examples/embedding/graphics_buffers/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_vertex.h>
FVM_Result fvm_graphics_device_create_with_geometry(
    const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend,
    const FVM_GraphicsPipelineBackend *pipeline, const FVM_GraphicsGeometryBackend *geometry,
    void *state, FVM_GraphicsDevice **out);
```

Создать устройство, провайдер которого копирует байты существующего буфера владельцу.
`config` и `backend` должны соответствовать [договору устройства](FVM_GRAPHICS_DEVICE_CREATE.ru.md).
`pipeline` — null или допустимое [расширение pipeline](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.ru.md).
`geometry` обязательна: точный размер, ABI [`FVM_GRAPHICS_GEOMETRY_ABI`](../include/flashvm/graphics_vertex.h#L15) и
ненулевой callback `buffer_read(state, buffer, offset, dst, bytes)`. Устройство
проверяет смещение и длину в байтах; callback синхронно копирует точный диапазон
заимствованного нативного буфера в память вызывающего. При отказе сохраняет
назначение и состояние провайдера, не входит повторно в VM/устройство.

Таблицы копируются. Непрозрачный `state` передаётся только при успехе и живёт
до уничтожения устройства. `out` получает устройство при [FVM_OK](../include/flashvm/flashvm.h#L44);
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — несовместимая/отсутствующая запись, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) —
ошибка выделения. При отказе владение и out неизменны. Все операции только в
потоке владельца; callback может блокировать на время копирования.
Прежний ABI v1 не меняется; CPU включает расширение. Окно, GPU и рисование
не подразумеваются.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_geometry` | function | [include/flashvm/graphics_vertex.h:40](../include/flashvm/graphics_vertex.h#L40) |
| `FVM_GRAPHICS_GEOMETRY_ABI` | macro / define | [include/flashvm/graphics_vertex.h:15](../include/flashvm/graphics_vertex.h#L15) |
| `FVM_GraphicsBackend` | struct | [include/flashvm/graphics_device.h:74](../include/flashvm/graphics_device.h#L74) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_GraphicsGeometryBackend` | struct | [include/flashvm/graphics_vertex.h:25](../include/flashvm/graphics_vertex.h#L25) |
| `FVM_GraphicsPipelineBackend` | struct | [include/flashvm/graphics_device.h:308](../include/flashvm/graphics_device.h#L308) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
