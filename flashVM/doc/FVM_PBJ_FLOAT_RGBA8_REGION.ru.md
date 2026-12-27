# fvm_pbj_float_rgba8_region

[English](FVM_PBJ_FLOAT_RGBA8_REGION.md) · [Геометрия фильтра](PBJ_FILTER_BOUNDS.ru.md) · [Учебный пример](../examples/embedding/pbj_rgba/README.ru.md)

## Назначение

Опубликовать прямоугольную часть вычисленной float-сетки PBJ в существующий
растр прямого RGBA8, в том числе с заполнением строк. Геометрию можно
получить через [fvm_pbj_filter_extended_grid](FVM_PBJ_FILTER_EXTENDED_GRID.ru.md).
Меняется только видимое пересечение. Каждый видимый отсчёт проверяется до
записи первого байта; остальное изображение и заполнение сохраняются.

## Синтаксис и параметры

Подключить [flashvm/pbj_rgba.h](../include/flashvm/pbj_rgba.h) и связать
программу с реализацией FlashVM PBJ на C либо библиотекой FlashVM.

```c
FVM_Result fvm_pbj_float_rgba8_region(
    const float *cells, size_t cell_count,
    size_t grid_width, size_t grid_height, unsigned int channels,
    int transparent, const FVM_PbjFilterRegion *region,
    FVM_RasterSurface *surface, size_t rgba_count);
```

| Параметр | Назначение |
| --- | --- |
| cells | Упакованный входной массив float, не NULL. |
| cell_count | Ровно grid_width × grid_height × channels; размер в байтах представим. |
| grid_width, grid_height | Положительные размеры сетки в отсчётах. |
| channels | 3 (RGB) или 4 (RGBA). |
| transparent | Ноль задаёт альфу 255; ненулевое значение использует альфу входа RGBA. RGB всегда непрозрачен. |
| region | Ненулевой указатель на прямоугольник source_x/y (столбцы/строки сетки), dest_x/y (пиксели растра), width и height (размеры в отсчётах/пикселях). Оба прямоугольника должны помещаться. Все шесть нулевых полей означают отсутствие операции. |
| surface | Ненулевой указатель на изменяемый [FVM_RasterSurface](../include/flashvm/raster.h#L16), положительные размеры, stride ≥ width × 4 и ненулевой pixels. |
| rgba_count | Доступные для записи байты по pixels, не менее (height - 1) × stride + width × 4. |

Каждая видимая конечная ячейка ограничивается [0,1] и округляется до ближайшего
байта, половины вверх, включая проверку альфы даже при её игнорировании.
Неконечные ячейки вне области не интерпретируются. Нет необязательных
параметров и значений по умолчанию.

## Результат и время жизни

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): прямоугольник скопирован либо задан канонический пустой
  прямоугольник при прочих корректных данных и растре. Остальная цель неизменна.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный указатель, ёмкость, переполнение,
  прямоугольник, число каналов или видимая неконечная ячейка; цель неизменна.

Нет выделения, блокирования, обратных вызовов, ссылок VM или зависимости от
бэкенда. Вход и выход не пересекаются; вызывающий владеет действительной
памятью и исключает параллельные изменения. Вызывающий заранее учитывает
работу и память либо использует частный буфер при отмене между тайлами.
Функция доступна из C90 и C++98. BitmapData отдельно использует существующие
правила округления через альфу и публикации; функция не выполняет композицию
сцены и не исполняет PBJ.

## Пример

См. [учебный пример C](../examples/embedding/pbj_rgba/main.c), который
записывает вертикальную сетку из двух пикселей в средний столбец растра
с заполнением. Выбрать source_x/y = 0/0, dest_x/y = 1/0, width = 1, height = 2.
Крайние столбцы и заполнение строк остаются неизменными.

Связанные функции: [fvm_pbj_rgba8_texture](FVM_PBJ_RGBA8_TEXTURE.ru.md),
[fvm_pbj_float_rgba8](FVM_PBJ_FLOAT_RGBA8.ru.md),
[реализация](../src/capi/pbj_rgba.c), [тесты](../tests/pbj_rgba.c),
[ShaderFilter](AVM2_SWF10_SHADER_FILTER.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_filter_extended_grid` | function | [include/flashvm/pbj_filter.h:95](../include/flashvm/pbj_filter.h#L95) |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
| `FVM_PbjFilterRegion` | struct | [include/flashvm/pbj_filter.h:47](../include/flashvm/pbj_filter.h#L47) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
