# fvm_graphics_device_draw_triangles_counted

[English](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.md) ·
[Вход хоста без учёта](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.ru.md)

```c
#include <flashvm/graphics_draw.h>
FVM_Result fvm_graphics_device_draw_triangles_counted(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count,
    FVM_GraphicsDrawWork work, void *work_state);
```

Договор пакета и транзакции как у обычного входа, плюс необязательный
синхронный callback учёта. Положительные единицы работы: две копии поверхности
RGBA8 с округлением вверх по 4096 байт, плюс две такие копии при наличии D24S8; затем единица на исходный треугольник и
пробу ограничивающего прямоугольника (пакетами по строкам). При null действуют
только нативные пределы. Любой результат не [FVM_OK](../include/flashvm/flashvm.h#L44) отменяет весь пакет и
возвращается вызывающему. При нуле треугольников callback не вызывается.
Состояние заимствовано, нельзя входить повторно в VM/устройство или менять
входы пакета. AS3 использует этот вход с текущим бюджетом исполнения и
остановкой worker.

Перед непустым рисованием проверяются слоты текстур; [tex](GRAPHICS_AGAL_TEXTURE.ru.md) добавляет верхнюю оценку чтений в бюджет и предел на пакет.

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

С 0.2807 пара с AGAL2 также учитывает единицу на статический token
каждого вызова вершины/фрагмента; прежние единицы помощников не дублируются.
Общий предел 16 777 216 посещений на draw действует и без callback.
См. [учёт работы AGAL2](GRAPHICS_AGAL2.ru.md#draw-work-02807).
Чистые пары AGAL1 сохраняют прежние значения.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_counted` | function | [include/flashvm/graphics_draw.h:90](../include/flashvm/graphics_draw.h#L90) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsDrawWork` | callback typedef | [include/flashvm/graphics_draw.h:88](../include/flashvm/graphics_draw.h#L88) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
