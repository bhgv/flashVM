# fvm_graphics_device_draw_triangles_to_texture

[English](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE.md) · [Договор](GRAPHICS_RENDER_TEXTURE.ru.md) · [Пример](../examples/embedding/graphics_draw/README.ru.md)

```c
#include "flashvm/graphics_draw.h"
FVM_Result fvm_graphics_device_draw_triangles_to_texture(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, FVM_GraphicsHandle indices,
    size_t first_index, size_t count, const FVM_GraphicsPipelineState *pipeline,
    FVM_GraphicsDrawWork work, void *work_state);
```

- device: живое заимствованное устройство потока владельца. Backbuffer не требуется.
- texture: живая своя RGBA8/RGBA16F 2D/cube, вызов не удерживает токен.
- face, level: существующие грань и mip от нуля.
- indices: живой INDEX_U16 своего устройства; first_index — позиция индекса, count — число треугольников (по три последовательных индекса).
- pipeline: null для полного viewport и defaults либо точный снимок, проверяемый относительно mip, без depth test/write и stencil.
- work и work_state: необязательный синхронный callback и заимствованное состояние. Нельзя входить повторно или менять ресурсы/состояние владельца. Единицы как в [counted draw](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.ru.md).

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует полный нарисованный mip либо проверяет ноль треугольников без callback. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный ввод, старый/чужой токен, диапазон, pipeline или обратная связь; [FVM_ERROR](../include/flashvm/flashvm.h#L45) — потеря устройства; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — отсутствует программа/слот; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — нет чтения, depth или превышен лимит; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — отказ scratch. Ошибки callback/провайдера передаются. При отказе нет частичной записи. Back/front, present_id, pipeline, другие mip/грани неизменны. Нет неявного present или постоянной цели. Позднее цель можно привязать для выборки. GPU/MSAA/RTT depth отсутствуют.

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — только CPU. Текстура сохраняет собственный физический формат.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_draw_triangles_to_texture` | function | [include/flashvm/graphics_draw.h:108](../include/flashvm/graphics_draw.h#L108) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
