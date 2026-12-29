# fvm_graphics_device_draw_triangles

[English](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.md) · [Обзор](GRAPHICS_DRAW.ru.md) ·
[Пример](../examples/embedding/graphics_draw/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_draw.h>
FVM_Result fvm_graphics_device_draw_triangles(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle indices, size_t first_index, size_t count);
```

Синхронно в потоке владельца. indices — живой буфер INDEX_U16 своего устройства.
first_index — позиция индекса от нуля; count — число треугольников (по три
индекса), не индексов. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет неверный токен или
диапазон. При count=0 проверяются только поверхность, токен и диапазон;
шейдер и callbacks не вызываются. Для непустой операции нужна выбранная
допустимая пара AGAL и все требуемые привязанные атрибуты.
[FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает отсутствующую программу/атрибуты; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) —
нет read/replace у провайдера, включён depth без attachment либо превышен предел работы.
Прочие ошибки провайдера, устройства, арифметики и памяти передаются вызывающему.
[FVM_OK](../include/flashvm/flashvm.h#L44) означает обновление back (или нулевую работу); только явный
[fvm_graphics_device_present](FVM_GRAPHICS_DEVICE_PRESENT.ru.md) публикует front.
При отказе откатывается весь пакет цвета и D24S8, не виден даже префикс треугольников.
См. [правила и ограничения эталона](GRAPHICS_DRAW.ru.md).

Перед непустым рисованием проверяются слоты текстур; [tex](GRAPHICS_AGAL_TEXTURE.ru.md) добавляет верхнюю оценку чтений в бюджет и предел на пакет.

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles` | function | [include/flashvm/graphics_draw.h:72](../include/flashvm/graphics_draw.h#L72) |
| `fvm_graphics_device_present` | function | [include/flashvm/graphics_device.h:166](../include/flashvm/graphics_device.h#L166) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
