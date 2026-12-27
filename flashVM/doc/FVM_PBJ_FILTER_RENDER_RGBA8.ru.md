# fvm_pbj_filter_render_rgba8

[English](FVM_PBJ_FILTER_RENDER_RGBA8.md) · [Геометрия фильтра PBJ](PBJ_FILTER_BOUNDS.ru.md) · [Исполняемый туториал C](../examples/embedding/pbj_filter_render/README.ru.md)

## Назначение

Исполнить скомпилированную конечную программу Pixel Bender на CPU над нативным
растром RGBA8. Независимый сервис фильтра можно использовать для изображения
хоста или будущего независимого растрового слоя списка отображения; он не
вызывает ActionScript и не требует объекта VM. Основной источник снимается,
весь расширенный выход вычисляется в частном float-буфере, и затем
публикуется только видимое пересечение. Растры источника и назначения могут
пересекаться даже при разных шагах строк. Используется прямой RGBA, без
дополнительных правил округления BitmapData через альфу.

## Синтаксис

Подключить [flashvm/pbj_filter_render.h](../include/flashvm/pbj_filter_render.h)
и связать с реализацией FlashVM PBJ на C либо библиотекой.

```c
FVM_Result fvm_pbj_filter_render_rgba8(
    const FVM_PbjFilterRender *request,
    const FVM_RasterSurface *source, size_t source_bytes,
    FVM_RasterSurface *destination, size_t destination_bytes,
    float *source_cells, size_t source_count,
    float *output_cells, size_t output_count);
```

| Аргумент | Назначение |
| --- | --- |
| request | Ненулевой указатель на параметры фильтра (ниже). |
| source, destination | Дескрипторы для чтения и записи соответственно: положительные размеры в пикселях, ненулевые буферы, прямой RGBA8; шаг не менее width × 4 байт. |
| source_bytes, destination_bytes | Доступные байты, не менее (height - 1) × stride + width × 4 для каждого растра. |
| source_cells, source_count | Частный изменяемый снимок, ровно ширина × высота источника × 4 float. |
| output_cells, output_count | Частный изменяемый результат, ровно расширенная ширина × высота × арность выхода плана float. Вычислить размеры через [fvm_pbj_filter_extended_grid](FVM_PBJ_FILTER_EXTENDED_GRID.ru.md); пустой размер не требует буферов. |

Два промежуточных массива не должны пересекаться друг с другом, обоими
растрами, параметрами и запросом. При пустом размере передать NULL/ноль.
Размер источника на каждой оси ограничен полупиксельной точностью
[`FVM_PBJ_TEXTURE_MAX_EXTENT`](../include/flashvm/pbj_texture.h#L13).

## Поля запроса

| Поле | Назначение |
| --- | --- |
| plan | Скомпилированный план с выборкой, арность выхода 3 или 4; удерживается вызывающим. |
| input, input_count | Точные числовые ячейки в порядке входов плана, включая ячейки координат при наличии; число равно арности входа. NULL допускается лишь при нулевом числе. |
| coordinate | Номер с нуля двух соседних float-ячеек XY, заменяемых в каждом отсчёте, либо [FVM_PBJ_GRID_NO_COORDINATE](../include/flashvm/pbj_grid.h#L13). |
| source_index | Индекс объявленной четырёхканальной текстуры формата (0–255). Источник указан явно и не обязан быть первым объявлением. |
| extensions | Знаковые размеры полей слева, сверху, справа, снизу; положительные расширяют, отрицательные обрезают. |
| x, y | Знаковый сдвиг исходного начала источника в назначении в пикселях. |
| transparent | Ноль задаёт альфу 255, ненулевое значение сохраняет альфу RGBA. RGB всегда непрозрачен. |
| extra, extra_opaque | Необязательная выборка прочих объявленных текстур и её данные; обязательна при нескольких текстурах и непустом выходе. Политика границ прочих текстур — у вызывающего. |
| poll, poll_opaque | Необязательный учёт работы/отмена до каждого отсчёта и его данные. |

Для основной текстуры действует [нулевая политика границ](FVM_PBJ_TEXTURE_SAMPLE.ru.md)
как у конечного CPU ShaderFilter. Центры начинаются в
(0.5 − leftExtension, 0.5 − topExtension); шаг равен пикселю по обеим осям.
Вычисляется вся положительная сетка даже при частичном или полном выходе за
назначение. Обратные вызовы могут менять лишь собственные данные, а не
план, параметры, буферы или запрос.

## Результат, владение, работа и ошибки

- [FVM_OK](../include/flashvm/flashvm.h#L44): видимый результат опубликован либо размер пуст.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверная форма, число входов, координатные ячейки,
  ёмкость промежуточных буферов или отсутствующая дополнительная выборка.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): арность не RGB/RGBA, основная текстура не RGBA либо
  ось основной текстуры превышает конечный профиль.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): переполнение расширенного размера либо размера буфера.
  Выделение здесь не выполняется.
- Иные статусы плана PBJ, выборки или опроса возвращаются вызывающему.

При ошибке байты цели (включая заполнение выравнивания) неизменны.
Промежуточные буферы могут содержать снимок или частичную сетку. Корректный
пустой размер пропускает буферы и вызовы; значения параметров и дополнительные
привязки не вычисляются. Нет вызовов по умолчанию или неявных приведений входа.
Опрос вызывается до каждого отсчёта выхода с абсолютным счётчиком
завершённых и общим числом; снимок и финальное преобразование синхронны.
Вызывающий учитывает память и работу и исключает параллельное изменение
растров, входов и буферов. План можно переиспользовать с независимой памятью.
При вызове нет выделений, блокирования, передачи владения или доступа к VM;
работает с C90/C++98 независимо от платформы и рендерера. Создание и
освобождение плана — отдельно.

## Туториал и связанные записи

[Нативный пример](../examples/embedding/pbj_filter_render/main.c)
создаёт план ближайшей выборки PBJ из написанных вручную команд формата,
расширяет один пиксель RGBA слева/справа и выводит
прозрачный–источник–прозрачный с неизменным заполнением строки.
[Реализация](../src/capi/pbj_filter_render.c) и
[регрессия](../tests/pbj_filter_render.c) проверяют применение на месте,
выборку дополнительной текстуры и отмену на последнем отсчёте.

Связанные функции: [fvm_pbj_number_plan_create](PBJ_NUMBER_PLAN.ru.md),
[fvm_pbj_rgba8_texture](FVM_PBJ_RGBA8_TEXTURE.ru.md),
[fvm_pbj_float_rgba8_region](FVM_PBJ_FLOAT_RGBA8_REGION.ru.md).
Это нативный растровый сервис. См. [нативный адаптер воспроизведения слоя](PBJ_SHADER_LAYER.ru.md).
Присваивание ShaderFilter объекту сцены и управляемый снимок ещё открыты.

[Карта независимых дополнительных текстур](FVM_PBJ_FILTER_TEXTURE_SET_INIT.ru.md) предоставляет callback без управляемого состояния.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_filter_render_rgba8` | function | [include/flashvm/pbj_filter_render.h:60](../include/flashvm/pbj_filter_render.h#L60) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `FVM_PBJ_GRID_NO_COORDINATE` | macro / define | [include/flashvm/pbj_grid.h:13](../include/flashvm/pbj_grid.h#L13) |
| `fvm_pbj_number_plan_create` | function | [include/flashvm/pbj_number_plan.h:22](../include/flashvm/pbj_number_plan.h#L22) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
| `FVM_PBJ_TEXTURE_MAX_EXTENT` | macro / define | [include/flashvm/pbj_texture.h:13](../include/flashvm/pbj_texture.h#L13) |
| `FVM_PbjFilterRender` | struct | [include/flashvm/pbj_filter_render.h:18](../include/flashvm/pbj_filter_render.h#L18) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
