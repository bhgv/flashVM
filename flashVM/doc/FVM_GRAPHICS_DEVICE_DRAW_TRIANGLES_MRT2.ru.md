# fvm_graphics_device_draw_triangles_mrt2

[English](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#mrt-draw-02817) · [Source / Исходник](../src/capi/graphics_draw_mrt.inc)

```c
#include <flashvm/graphics_render_mrt.h>
FVM_Result fvm_graphics_device_draw_triangles_mrt2(
    FVM_GraphicsDevice *device, const FVM_GraphicsMrtAttachments2 *attachments,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline,
    const FVM_GraphicsStencilState *stencil, void *depth, size_t depth_bytes,
    FVM_GraphicsDrawWork work, void *work_state);
```

## Назначение

Отрисовать диапазон индексных треугольников в независимые уровни RGBA8/RGBA16F
с одним вычислением привязанного AGAL-фрагмента на пробу растра.
С 0.2817, заголовок C89 и библиотека FlashVM. Без допуска GPU и AVM2.

## Параметры

- device: живое встроенное CPU-устройство, поток владельца; без активной области текстуры и constrained-профиля.
- attachments: [FVM_GraphicsMrtAttachments2](../include/flashvm/graphics_render_mrt.h#L28) точного размера; color[0] обязателен, color[1..3] необязателен (нулевые owner, token, face и level пустого слота). Разные живые RGBA8/RGBA16F-текстуры (half с 0.2823) своего устройства с одинаковой шириной и высотой выбранных уровней; face 0 для 2D или 0..5 куба, level в выделенном диапазоне mip. Маска точно совпадает с выходами готового привязанного шейдера.
- indices: живой типизированный индексный буфер; first_index — номер элемента, count — число треугольников.
- pipeline: допустимое состояние размера цели; NULL — обычный viewport, replace, все каналы, без теста/записи глубины. Общие параметры для целей, у каждой свой прежний цвет для blend в исходном формате. С 0.2825 для half доступны [все пары и SOURCE_OVER](GRAPHICS_AGAL2.ru.md#half-blend-02825). Для SOURCE_OVER обе альфы в [0,1]. Включённые конечные каналы [-65504,65504] округляются в binary16 к ближайшему/чётному; маскированные слова неизменны, точный вычисленный ноль — +0.
- stencil: необязательное допустимое двустороннее состояние точного размера; NULL — ALWAYS/KEEP/обычные маски. При передаче требует depth.
- depth: необязательная инициализированная доступная для записи D24S8 вызывающего, LE D24 + S8, строки сверху; depth_bytes ровно width*height*4, либо NULL и 0 без глубины. Тест/запись глубины требуют depth.
- work и work_state: необязательный синхронный [FVM_GraphicsDrawWork](../include/flashvm/graphics_draw.h#L88) и заимствованное состояние. Callback не должен повторно вызывать/изменять устройство или записи. Копии учитываются по каждой цели; действуют прежние пределы растра и шейдера.

## Результат

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует все уровни и глубину вместе; ноль треугольников проверяет
цели, состояние и диапазон индексов, не требуя программу. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) —
неверные записи, дубли/старые/чужие токены, разные размеры, обратная связь,
неверная D24S8 или диапазон, недопустимая альфа source-over или цвет half вне конечного диапазона. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — не CPU/constrained/активная область,
недопустимая кодировка, несовпадение маски, depth без D24S8 или предел работ.
[FVM_ERROR](../include/flashvm/flashvm.h#L45) — lost/неготовность; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — отказ выделения scratch.
Ошибки вычисления/callback передаются. Любой отказ сохраняет цели, резидентность
и глубину. Нет неявных clear, present, mip и удержания scratch; без alias и
параллельного доступа.

## Пример

```c
FVM_GraphicsMrtAttachments2 targets;
memset(&targets, 0, sizeof(targets));
targets.struct_size = sizeof(targets);
targets.color[0].texture = color;
targets.color[1].texture = normal;
/* Bound shader writes oc0 and oc1. / Шейдер пишет oc0 и oc1. */
status = fvm_graphics_device_draw_triangles_mrt2(device, &targets, indices,
    0, 1, NULL, NULL, NULL, 0, NULL, NULL);
```

[Полный исполняемый пример](../tests/graphics_program_agal2_mrt_draw.c).

[fvm_graphics_device_draw_triangles_mrt_ex](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.ru.md) — 0.2827, независимые маски и смешивание, необязательные массивы проб MSAA.

Встроенное эталонное устройство сохраняет CPU-хранилище; с 0.2961 допустимые вызовы RGBA8 MRT с одной пробой могут использовать [адаптер GLES](STAGE3D_GLES.ru.md#нативный-rgba8-mrt-02961), если подключён. Другие состояния использует эталонный путь.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_draw_triangles_mrt2` | function | [include/flashvm/graphics_render_mrt.h:65](../include/flashvm/graphics_render_mrt.h#L65) |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsMrtAttachments2` | struct | [include/flashvm/graphics_render_mrt.h:28](../include/flashvm/graphics_render_mrt.h#L28) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:334](../include/flashvm/graphics_device.h#L334) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
