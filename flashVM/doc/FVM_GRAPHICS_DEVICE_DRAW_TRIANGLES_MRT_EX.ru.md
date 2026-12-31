# fvm_graphics_device_draw_triangles_mrt_ex

[English](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#mrt-msaa-02827) · [C90](../include/flashvm/graphics_render_mrt_ex.h)

С 0.2827 библиотека flashvm рисует в несколько уровней за одну транзакцию.
Встроенное эталонное устройство с необязательным GLES без constrained и активной текстурной области. Синхронно
в потоке владельца. Память вызывающего не пересекается и заимствуется
до возврата. Нет повторного входа и параллельного изменения данных.

## Вызов

```c
#include <flashvm/graphics_render_mrt_ex.h>
FVM_Result fvm_graphics_device_draw_triangles_mrt_ex(FVM_GraphicsDevice *device,
    const FVM_GraphicsMrtAttachments2 *attachments, const FVM_GraphicsMrtOptions *options,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    const FVM_GraphicsPipelineState *pipeline, const FVM_GraphicsStencilState *stencil,
    void *depth, size_t depth_bytes, FVM_GraphicsDrawWork work, void *work_state);
```

## Параметры и результаты

- device, attachments, indices, first_index (элементы), count (треугольники),
  pipeline, stencil, work и work_state имеют [общий договор MRT](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.ru.md).
  Необходимы разные живые текстуры одинакового размера выбранных уровней,
  обязательный oc0 и точное совпадение с маской шейдера.
- options равный NULL выбирает прежнее поведение. Иначе обнулить запись,
  задать точный struct_size и samples N из 1/2/4/8. Биты overrides выбирают
  присоединённые выходы с отдельными blend и color_mask. Остальные наследуют
  pipeline. Неиспользуемые поля равны нулю.
- При N > 1 color[i].samples может указывать на доступный для записи массив
  длины sample_bytes ровно P × N × B для P пикселей и B=4 (RGBA8) либо
  B=8 (конечный RGBA16F LE). Строки сверху, внутри пикселя по порядку проб.
  При load_samples=1 массив содержит исходные пробы. При 0 исходный цвет
  берётся из текстуры для всех проб. Успех сохраняет пробы в массиве.
  Без массива задавать NULL, 0 байт и load_samples=0.
- depth — общий инициализированный D24S8 с тем же порядком, depth_bytes
  ровно 4PN. Если проверки и запись отключены, допускаются NULL и 0.
  Временная память MSAA ограничена суммарно 256 МиБ на пробы, итоговые
  цвета и depth. Учитываются копии, импорт и усреднение по пробам каждой цели.
- [FVM_OK](../include/flashvm/flashvm.h#L44) публикует все уровни, массивы и depth. При нуле треугольников
  проверяются описания и диапазоны без чтения массивов. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47)
  при ошибках полей, длины, неконечных проб, обратной связи или переполнения
  half. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) при недоступном режиме, маске шейдера или исчерпании
  лимита работы. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при превышении бюджета или ошибке выделения.
  [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере устройства. Ошибки callback передаются без публикации.

## Пример

При подготовленных targets и программе записать только красный в oc0,
сохранив общий режим остальных выходов. Нужен также заголовок string.h.

```c
FVM_GraphicsMrtOptions opts;
memset(&opts, 0, sizeof(opts));
opts.struct_size = sizeof(opts);
opts.samples = 4;
opts.overrides = 1U;
opts.color[0].color_mask = FVM_GRAPHICS_WRITE_RED;
opts.color[0].blend = FVM_GRAPHICS_BLEND_REPLACE;
status = fvm_graphics_device_draw_triangles_mrt_ex(device, &targets, &opts,
    indices, 0, 1, NULL, NULL, NULL, 0, NULL, NULL);
```

[Проверка повторного использования и отката](../tests/graphics_half_mrt_msaa.inc) ·
[Транзакция](../src/capi/graphics_draw_mrt.inc) · [Пробы](../src/capi/graphics_mrt_samples.inc)

С 0.2963 RGBA8 с одной пробой допускает [отдельные маски и смешивание в GLES](STAGE3D_GLES.ru.md#gles-indexed-mrt-02963). При отсутствии функций или неподдерживаемом состоянии используется CPU; контракт не меняется.

С 0.2965 [конечные half-цели](STAGE3D_GLES.ru.md#gles-half-mrt-02965) с одной пробой могут использовать GLES для доказанных прямых констант REPLACE и точной упаковки binary16. Остальные случаи выбирают эталонный CPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_BLEND_REPLACE` | enum constant | [include/flashvm/graphics_device.h:311](../include/flashvm/graphics_device.h#L311) |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `FVM_GRAPHICS_WRITE_RED` | macro / define | [include/flashvm/graphics_device.h:263](../include/flashvm/graphics_device.h#L263) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsMrtAttachments2` | struct | [include/flashvm/graphics_render_mrt.h:28](../include/flashvm/graphics_render_mrt.h#L28) |
| `FVM_GraphicsMrtOptions` | struct | [include/flashvm/graphics_render_mrt_ex.h:31](../include/flashvm/graphics_render_mrt_ex.h#L31) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:334](../include/flashvm/graphics_device.h#L334) |
| `FVM_GraphicsStencilState` | struct | [include/flashvm/graphics_stencil.h:45](../include/flashvm/graphics_stencil.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
