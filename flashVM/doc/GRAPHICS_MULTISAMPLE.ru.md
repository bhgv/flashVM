# Многовыборочная эталонная backbuffer и текстурные цели (R16)

[English](GRAPHICS_MULTISAMPLE.md) · [Растеризация](GRAPHICS_DRAW.ru.md) · [Пример](../examples/embedding/graphics_multisample/README.ru.md)

Встроенное CPU-устройство сохраняет 2, 4 или 8 проб цвета и необязательной
D24S8 на пиксель backbuffer или выбранной текстуры. Обычная пара RGBA8 back/front, ABI callback
провайдера и открытые структуры конфигурации не меняются. Массивы проб
принадлежат общему устройству, не вызывающему и не GPU. Шейдер выполняется
для каждой покрытой пробы (sample-rate shading; не доказательство
эквивалентности аппаратной MSAA с вычислением шейдера на пиксель).

| Проб | Смещения (x,y) внутри пикселя по порядку |
| --- | --- |
| 1 | (0.5, 0.5) |
| 2 | (0.25, 0.25), (0.75, 0.75) |
| 4 | (0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875) |
| 8 | (1,11), (3,3), (5,15), (7,7), (9,9), (11,1), (13,13), (15,5), каждое число делится на 16 |

Отсечение, cull, scissor и покрытие top-left общие. Depth/stencil,
discard, blending, маска записи и фрагментный вычислитель независимы
для каждой пробы. Перспективные varying и производные текстуры используют
положение пробы и смещения соседей на один пиксель.

Успешный draw разрешает каждый канал прямого RGBA8 независимо,
округляя среднее байтов проб (половины вверх). Нет коррекции гаммы
или alpha-premultiplication. Разрешённая back публикуется только при
успехе; цвет и глубина проб сохраняются для следующих draw, clear и present.
Front изменяется лишь при present. Ошибка геометрии, шейдера, бюджета,
остановка либо отказ preflight resolve сохраняет цвет и depth/stencil,
включая отдельные пробы.

Для P пикселей и N=2, 4 или 8 постоянные поверхности занимают 8P+4PN
байт, плюс 4PN для необязательной D24S8. Старый N=1 — только 8P и
необязательные 4P. Общий логический бюджет с ресурсами; рабочая память
draw/resolve ограничена этими размерами и вне постоянного бюджета.
Учёт draw включает посещения проб, выборку текстуры каждой пробы,
копирование и resolve. Чтение D24S8 — по пикселям и пробам, четыре байта
на пробу; чтение цвета — обычная разрешённая RGBA8.

## API

- [fvm_graphics_device_configure_reference_multisample](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.ru.md)
- [fvm_graphics_device_set_render_texture_multisample](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.ru.md)
- [fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.ru.md)
- [fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.ru.md)
- [fvm_graphics_device_clear_reference](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.ru.md)

Текстурная цель независимо допускает 1/2/4/8 проб; дополнительный цвет занимает 4PN (RGBA8) или 8PN (RGBA16F),
необязательная D24S8 занимает 4PN байт при N > 1, сверх уже выделенной
однопробной текстуры (N=1 — только необязательные 4P). Новая область
начинается из разрешённой базовой грани, с depth=1/stencil=0. Clear или
внешний upload в эту грань инвалидирует кэш цветов; следующий draw учитывает
и разворачивает разрешённые пиксели во все пробы в закрытом scratch.
Каждый успешный draw делает resolve в текстуру; пробы живут до выхода из
области, не между выборами. Отказ сохраняет прежние данные. Другие грани/mip
и backbuffer независимы. Успешные dispose цели, present, перенастройка,
потеря и удаление устройства освобождают временные массивы.

Нет аппаратной MSAA, MRT, неявной генерации mip, явного GPU resolve и
приёмки исторических шаблонов/точности Adobe.
[AS3 configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) и
[setRenderToTexture](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) допускают
0, 2, 4 и 8; проверка SWF13 из исходников требует ASC и пока не выполнена.

[Реализация](../src/capi/graphics_multisample.c) · [Независимый тест](../tests/graphics_multisample.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — очистка half на CPU нормирует байты, снимок с насыщением до RGBA8. Размеры точного чтения half и D24S8 независимы.

[fvm_graphics_device_draw_triangles_mrt_ex](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.ru.md) — 0.2827, независимые маски и смешивание, необязательные массивы проб MSAA.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:31](../include/flashvm/graphics_multisample.h#L31) |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:59](../include/flashvm/graphics_multisample.h#L59) |
| `fvm_graphics_device_set_render_texture_multisample` | function | [include/flashvm/graphics_multisample.h:50](../include/flashvm/graphics_multisample.h#L50) |
<!-- source-links:end -->
