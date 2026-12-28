# Многовыборочная эталонная backbuffer (R16)

[English](GRAPHICS_MULTISAMPLE.md) · [Растеризация](GRAPHICS_DRAW.ru.md) · [Пример](../examples/embedding/graphics_multisample/README.ru.md)

Встроенное CPU-устройство сохраняет 2 или 4 пробы цвета и необязательной
D24S8 на пиксель backbuffer. Обычная пара RGBA8 back/front, ABI callback
провайдера и открытые структуры конфигурации не меняются. Массивы проб
принадлежат общему устройству, не вызывающему и не GPU. Шейдер выполняется
для каждой покрытой пробы (sample-rate shading; не доказательство
эквивалентности аппаратной MSAA с вычислением шейдера на пиксель).

| Проб | Смещения (x,y) внутри пикселя по порядку |
| --- | --- |
| 1 | (0.5, 0.5) |
| 2 | (0.25, 0.25), (0.75, 0.75) |
| 4 | (0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875) |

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

Для P пикселей и N=2 или 4 постоянные поверхности занимают 8P+4PN
байт, плюс 4PN для необязательной D24S8. Старый N=1 — только 8P и
необязательные 4P. Общий логический бюджет с ресурсами; рабочая память
draw/resolve ограничена этими размерами и вне постоянного бюджета.
Учёт draw включает посещения проб, выборку текстуры каждой пробы,
копирование и resolve. Чтение D24S8 — по пикселям и пробам, четыре байта
на пробу; чтение цвета — обычная разрешённая RGBA8.

## API

- [fvm_graphics_device_configure_reference_multisample](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.ru.md)
- [fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.ru.md)
- [fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.ru.md)
- [fvm_graphics_device_clear_reference](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.ru.md)

Текстурные цели имеют одну пробу и не меняют пробы backbuffer.
Успешная перенастройка, потеря и удаление устройства освобождают пробы.
Пока нет 8x, аппаратной MSAA, многовыборочной RTT, явного GPU resolve,
приёмки исторических шаблонов/точности Adobe.
[AS3 configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) допускает
0, 2 и 4 через тот же путь; проверка SWF13 из исходников требует ASC и пока
не выполнена.

[Реализация](../src/capi/graphics_multisample.c) · [Независимый тест](../tests/graphics_multisample.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:30](../include/flashvm/graphics_multisample.h#L30) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:39](../include/flashvm/graphics_multisample.h#L39) |
<!-- source-links:end -->
