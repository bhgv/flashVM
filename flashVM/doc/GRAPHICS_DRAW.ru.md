# Индексированное эталонное рисование цвета (R16)

[English](GRAPHICS_DRAW.md) · [Устройство](GRAPHICS_DEVICE.ru.md) ·
[Атрибуты](GRAPHICS_VERTEX.ru.md) · [Программы AGAL](GRAPHICS_PROGRAM.ru.md) ·
[Туториал C90](../examples/embedding/graphics_draw/README.ru.md)

CPU-устройство выполняет индексированное рисование треугольников без GPU,
окна, драйвера или нового парсера шейдеров. Оно читает существующую типизированную
геометрию, использует выбранную допустимую пару AGAL и константы устройства,
отсекает в однородных координатах и выполняет фрагментную программу в покрытых
центрах пикселей. Clip-пространство: x/y в [-w,w], z в [0,w]. Эталонное правило:
лицевой обход по часовой стрелке в экранных координатах сверху слева. Это ещё
не попиксельный эталон Adobe. Перспективно корректная интерполяция varying
использует реальные выходы вершин. Учитываются viewport, scissor, culling,
смешивание replace/source-over, [пары множителей](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md), маска цвета; discard сохраняет пиксель.

Необязательный ABI эталонной поверхности выполняет синхронное чтение и
транзакционную замену настроенной back-поверхности RGBA8. Временная память —
одна копия back RGBA8 и, при наличии, одна копия [D24S8](GRAPHICS_DEPTH.ru.md)
дополнительно к постоянному бюджету устройства.
Работа ограничена [FVM_GRAPHICS_DRAW_MAX_TRIANGLES](../include/flashvm/graphics_draw.h#L15) и [FVM_GRAPHICS_DRAW_MAX_SAMPLES](../include/flashvm/graphics_draw.h#L17).
Отказ сохраняет обе цветовые поверхности и D24S8 целиком, включая ранее обработанные треугольники
того же пакета. Только явный present публикует back на front.

[AS3 drawTriangles](AVM2_CONTEXT3D_DRAW_TRIANGLES.ru.md).

## API

- [fvm_graphics_device_create_with_reference_draw](FVM_GRAPHICS_DEVICE_CREATE_WITH_REFERENCE_DRAW.ru.md)
- [fvm_graphics_device_draw_triangles](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.ru.md)
- [fvm_graphics_device_draw_triangles_counted](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_COUNTED.ru.md)
- [fvm_graphics_vertex_bind](FVM_GRAPHICS_VERTEX_BIND.ru.md)
- [fvm_graphics_program_bind](FVM_GRAPHICS_PROGRAM_BIND.ru.md)
- [fvm_graphics_device_set_pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md)

Depth и [stencil](GRAPHICS_STENCIL.ru.md) требуют необязательного D24S8. [Выборка текстур](GRAPHICS_AGAL_TEXTURE.ru.md) поддержана; [Разовый нативный RTT](GRAPHICS_RENDER_TEXTURE.ru.md) поддерживает отдельный цветовой target; постоянный выбор AS3 и композиция Stage поддержаны в CPU-пути. Автоматический LOD вычисляется по центру и соседям справа/снизу; [Нативные 2x/4x пробы backbuffer и resolve](GRAPHICS_MULTISAMPLE.ru.md) поддержаны; многовыборочная RTT, GPU и историческое соответствие открыты. Вырожденная вершина
отсечённого многоугольника с W=0 отклоняется. Старые провайдеры не обязаны
поддерживать этот ABI; скрытого fallback нет.
[Нативная пиксельная регрессия](../tests/graphics_draw.c) проверяет покрытие,
перспективу, отсечение и откат.

[Состояния конвейера AS3](AVM2_CONTEXT3D_PIPELINE.ru.md).

Перед непустым рисованием проверяются слоты текстур; [tex](GRAPHICS_AGAL_TEXTURE.ru.md) добавляет верхнюю оценку чтений в бюджет и предел на пакет.

Для [нативной области цели](GRAPHICS_RENDER_TARGET.ru.md) draw направляет пакет в выбранную грань и использует её размеры, pipeline и D24S8.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_reference_draw` | function | [include/flashvm/graphics_draw.h:43](../include/flashvm/graphics_draw.h#L43) |
| `fvm_graphics_device_draw_triangles` | function | [include/flashvm/graphics_draw.h:71](../include/flashvm/graphics_draw.h#L71) |
| `fvm_graphics_device_draw_triangles_counted` | function | [include/flashvm/graphics_draw.h:84](../include/flashvm/graphics_draw.h#L84) |
| `fvm_graphics_device_set_pipeline` | function | [include/flashvm/graphics_device.h:362](../include/flashvm/graphics_device.h#L362) |
| `FVM_GRAPHICS_DRAW_MAX_SAMPLES` | macro / define | [include/flashvm/graphics_draw.h:17](../include/flashvm/graphics_draw.h#L17) |
| `FVM_GRAPHICS_DRAW_MAX_TRIANGLES` | macro / define | [include/flashvm/graphics_draw.h:15](../include/flashvm/graphics_draw.h#L15) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:98](../include/flashvm/graphics_program.h#L98) |
| `fvm_graphics_vertex_bind` | function | [include/flashvm/graphics_vertex.h:88](../include/flashvm/graphics_vertex.h#L88) |
<!-- source-links:end -->
