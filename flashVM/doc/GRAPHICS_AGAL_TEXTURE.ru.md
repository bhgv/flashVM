# Текстурные инструкции AGAL1 и слоты fs (R15/R16)

[English](GRAPHICS_AGAL_TEXTURE.md) · [План AGAL](GRAPHICS_PROGRAM.ru.md) · [Сэмплер](GRAPHICS_SAMPLER.ru.md) · [AS3](AVM2_CONTEXT3D_SET_TEXTURE_AT.ru.md)

Общий C-декодер допускает фрагментную команду `tex destination,coordinate,fsN` в том же неизменном плане AGAL1. Проверяет отдельный 64-битный операнд little endian: номер слота 16 бит (0–7), знаковый bias 8 бит в восьмых LOD, резервный байт ноль, тип 5 и резервные биты, формат, размерность, специальные флаги, wrap, mip, filter. Допущены RGBA (формат 0), DXT1 (1), DXT5 (2), 2D (размерность 0) или cube (1), специальные флаги ноль, clamp/repeat (куб только clamp), nearest/linear, mip none/nearest/linear. Другие размерности, прочие сжатые/float/video форматы, специальные флаги, анизотропия, разный wrap по осям и вершинный tex не поддерживаются. Разные состояния одного слота отклоняются; bias отдельных команд может различаться. Разметка соответствует [руководству AGAL](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf) (Sampler field format) и [сдвигам полей ассемблера Adobe](https://github.com/Gamua/Starling-Framework/blob/master/starling/src/com/adobe/utils/AGALMiniAssembler.as). Некорректный формат или связывание varying сохраняет прежнюю пару.

Источник координат — xy для 2D, xyz для куба после swizzle независимо от маски назначения; результат RGBA в [0,1]. Проверяются только используемые компоненты, неинициализированные временные или отсутствующие varying отклоняются. Автономный вызов CPU по-прежнему использует явный LOD **ноль плюс знаковый bias** (ограничение доступными уровнями), поскольку экранной геометрии нет. Индексная растеризация выбирает неявный LOD при включённых mip. Без mip — всегда уровень ноль.

## Эталонный неявный LOD

Для каждого покрытого пикселя растеризатор вычисляет перспективно-корректные varying в центре пикселя, на один пиксель вправо и вниз из того же треугольника, даже вне покрытия или scissor. Три набора регистров синхронно исполняют проверенный план: учитываются преобразования координат, swizzle и зависимые чтения текстур. Только центр публикует цвет/глубину/stencil. KIL соседа не прекращает вычисление его координат.

Для 2D выбирается большая евклидова длина двух разностей координат после умножения на ширину/высоту базового уровня и **до** clamp или repeat. LOD — log2 этой длины плюс знаковый bias в восьмых. Для куба направления проецируются на доминирующую грань центрального направления; при пересечении соседом плоскости проекции консервативно выбирается самый грубый уровень. Нулевой footprint выбирает базовый уровень даже при конечном bias. Недопустимая экстраполяция или неопределённая арифметика только у соседа исключает его; без обоих соседей используется LOD ноль плюс bias. Ошибка центра либо чтения провайдера отменяет весь пакет. Прежняя интерполяция уровней nearest/linear и их пределы сохраняются.

См. [исполнитель AGAL](../src/capi/agal_eval.c), [вычисление footprint](../src/capi/agal_sample.c) и [растеризатор](../src/capi/graphics_draw_raster.c). Это детерминированные правые/нижние разности, не точное соответствие GPU-quad 2×2, анизотропной фильтрации или бесшовной фильтрации куба. Публичный ABI не изменён.

Устройство хранит восемь слабых токенов текстур независимо от программы и констант, изначально пустых. Привязка живой своей 2D/cube либо нулевой токен для снятия; неверная привязка ничего не меняет. Перенастройка и загрузка программы сохраняют слоты; удаление/потеря очищают. До вычисления и непустого рисования все используемые слоты проверяются на размерность и поддержку чтения, даже если последующий discard не использует отсчёт. Пустой слот даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49), неверная размерность [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), нет чтения [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Ошибка чтения, арифметики центра или бюджета сохраняет выход и не публикует весь пакет. Нет нового ABI провайдера, выделения на отсчёт или GPU-объектов.

Рисование вычисляет верхнюю оценку чтений на фрагмент (1 или 4 текселя, удвоение при linear mip для каждой команды). При наличии любой mip-выборки оценка учитывает все три набора регистров, в том числе предыдущие чтения без mip; callback дополнительно учитывает две команды соседей на каждую команду фрагментного плана. Перед исполнением покрытого фрагмента, дошедшего до шейдера, эта оценка взимается через callback бюджета; действует общий предел 16 777 216 чтений по 4 байта на вызов. При отказе весь пакет откатывается. Учёт без текстур прежний.

GLSL 1.20 и ESSL 1.00 выдают sampler2D/samplerCube uniform fvm_fsN, вызовы texture2D/textureCube; при включённых mip ненулевой bias выдаётся точной дробью. Будущий backend должен установить wrap, filter, mip, начало координат/разметку по неизменным метаданным. GLSL использует производные драйвера; точное соответствие с CPU пока не проверено. Текст независимо компилируется и исполняется программной Mesa; FlashVM пока не отправляет его автоматически GPU.

## Справка C

- [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.ru.md)
- [fvm_graphics_texture_get_bound](FVM_GRAPHICS_TEXTURE_GET_BOUND.ru.md)
- [fvm_graphics_program_sampler](FVM_GRAPHICS_PROGRAM_SAMPLER.ru.md)

[Нативные тесты](../tests/graphics_agal_texture_fixture.inc), [индексный квадрат](../tests/graphics_textured_draw_fixture.inc), [пиксельные эталоны LOD](../tests/graphics_lod_fixture.inc), [пример AS3](../examples/actionscript/swf13_stage3d_draw/README.ru.md). [Разовый цветовой RTT](GRAPHICS_RENDER_TEXTURE.ru.md) пишет в обычную RGBA-текстуру. Постоянная цель AS3, D24S8 и CPU backbuffer/RTT MSAA поддержаны. Расширенный ATF, переопределение состояния сэмплера, GPU и историческое сравнение открыты.

Формат fs обязан совпасть с логической кодировкой текстуры до любых изменений. GLSL и CPU используют развёрнутые RGBA8-данные. [fvm_graphics_program_sampler_encoding](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:212](../include/flashvm/graphics_program.h#L212) |
| `fvm_graphics_program_sampler_encoding` | function | [include/flashvm/graphics_program.h:221](../include/flashvm/graphics_program.h#L221) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:107](../include/flashvm/graphics_sampler.h#L107) |
| `fvm_graphics_texture_get_bound` | function | [include/flashvm/graphics_sampler.h:113](../include/flashvm/graphics_sampler.h#L113) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
