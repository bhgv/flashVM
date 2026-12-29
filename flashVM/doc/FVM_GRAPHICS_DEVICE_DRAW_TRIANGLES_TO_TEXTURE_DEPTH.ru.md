# fvm_graphics_device_draw_triangles_to_texture_depth

[English](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE_DEPTH.md) · [Обзор](GRAPHICS_RENDER_TEXTURE.ru.md) · [Туториал](../examples/embedding/graphics_draw/README.ru.md)

```c
#include <flashvm/graphics_render_texture_depth.h>
FVM_Result fvm_graphics_device_draw_triangles_to_texture_depth(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture,
    unsigned int face, unsigned int level, FVM_GraphicsHandle indices,
    size_t first_index, size_t count, const FVM_GraphicsPipelineState *pipeline,
    const FVM_GraphicsStencilState *stencil, void *depth, size_t depth_bytes,
    FVM_GraphicsDrawWork work, void *work_state);
```

Библиотека flashvm. Рисовать в грань/mip живой текстуры с явной D24S8
вызывающего. Геометрия, AGAL, viewport, запрет feedback, учёт работы и
проверка индексов как в [разовом рисовании цвета](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE.ru.md).
Поток владельца передаёт активное устройство, его токен текстуры и INDEX_U16,
грань/mip и первый индекс от нуля, число треугольников, необязательный pipeline.
Null pipeline задаёт полный viewport цели. Необязательный снимок stencil:
точный struct_size, допустимые действия/сравнения граней, reference/read/write
в 0..255; null означает ALWAYS/KEEP и обычные маски.

Depth — ненулевой доступный для записи инициализированный массив: строки
сверху, четыре байта на пиксель выбранного mip — беззнаковая нормированная
глубина LE24 и беззнаковый S8. Ровно depth_bytes = ширина × высота mip × 4.
Без совмещения с другими параметрами. Для depth 1 и S8 0 задать каждому
пикселю `{255,255,255,0}`. Вызывающий владеет массивом между вызовами,
может очищать, сохранять или освобождать. Не менять из callback.
Устройство не удерживает выделений. Необязательный синхронный callback work
без повторного входа: бюджет цветного RTT плюс две округлённые копии D24S8.
Null work — без внешнего учёта.

Проверки до callback. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47):
неверный токен/диапазон/грань/mip/состояние или размер depth, feedback.
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): нет привязки.
[FVM_ERROR](../include/flashvm/flashvm.h#L45): потеря устройства, отказ work/провайдера.
[FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): нет чтения или превышен лимит.
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): отказ scratch.
Другие ошибки callback передаются без изменений. При [FVM_OK](../include/flashvm/flashvm.h#L44)
цвет атомарно загружается до копирования D24S8; при отказе загрузки
D24S8 вызывающего прежняя. Ноль треугольников проверяет параметры без
чтения/рисования. Без неявного clear, present, изменения backbuffer,
учёта удерживаемого хранилища и утверждений о GPU. [Точная регрессия](../tests/graphics_render_texture_depth.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — очистка half на CPU нормирует байты, снимок с насыщением до RGBA8. Размеры точного чтения half и D24S8 независимы.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_draw_triangles_to_texture_depth` | function | [include/flashvm/graphics_render_texture_depth.h:36](../include/flashvm/graphics_render_texture_depth.h#L36) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
