# fvm_graphics_mesh_draw

[English](FVM_GRAPHICS_MESH_DRAW.md) · [Владение mesh](FVM_GRAPHICS_MESH_BUILD.ru.md) · [Выборка UVT](FVM_GRAPHICS_MESH_SAMPLE.ru.md) · [Независимая запись](FVM_MOVIE_RASTER_MESH.ru.md) · [Пиксельный урок C89](../examples/embedding/graphics_mesh_draw/README.ru.md)

## API

```c
FVM_Result fvm_graphics_mesh_draw(
    const FVM_GraphicsMesh *mesh, FVM_RasterSurface *dst,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
    unsigned long max_work);
```

[Объявление](../include/flashvm/graphics_mesh.h#L96) · [Реализация](../src/capi/graphics_mesh_draw.cpp#L130) · [Пиксельный тест](../tests/avm2_graphics_mesh_draw.cpp)

| Параметр | Назначение |
|---|---|
| mesh | Заимствованный проверенный mesh; x/y в пикселях назначения. |
| dst | Заимствованная доступная для записи поверхность с прямым RGBA, до 4096², шаг не меньше 4×ширины, произведение шага и высоты не больше INT_MAX. |
| solid | Источник с прямым RGBA при bitmap=null. |
| bitmap | Необязательный заимствованный [FVM_BitmapPaint](../include/flashvm/bitmap_paint.h#L10); используются поверхность, repeat, smoothing, поканальные multiply/add; матрица игнорируется. У всех рисуемых треугольников должны быть UV или UVT. |
| max_work | Положительный предел суммы числа пикселей в отсечённых bounding box треугольников, до [FVM_GRAPHICS_MESH_MAX_RASTER_WORK](../include/flashvm/graphics_mesh.h#L21) (33 554 432). |

## Поведение и результат

Растр проверяет центры пикселей, включает только верхнее/левое ребро и обрабатывает оба направления обхода. У двух смежных треугольников с одинаковыми вершинами общее ребро покрывается один раз. Перекрытия компонуются в порядке источника операцией over с прямой альфой. Для текстуры нормализованные U/V умножаются на ширину/высоту источника; UV аффинный, UVT перспективно-корректный. [Проекция устройства](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) отсекает и преобразует UV или UVT до отрисовки. Покрытие и интерполяция используют одни значения рёбер; общие рёбра вычисляются с каноническим порядком концов. Ближайшая или билинейная фильтрация с учётом альфы, повтор и продолжение края используют существующий sampler bitmap paint.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует только активные байты, оставляя padding строк. Пустая/полностью отсечённая коллекция ничего не меняет в графическом профиле. Совпадение источника и назначения допустимо: исходные байты читаются до публикации. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверной поверхности/стиле/mesh или отсутствии UV. [FVM_ERROR](../include/flashvm/flashvm.h#L45) при превышении лимита; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при ошибке выделения staging. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) в профиле без графики после валидации. При ошибке назначение не изменяется.

## Границы

Это эталонный C API в координатах устройства, не метод AS3, не сохраняемый растр display list и не Stage3D. Нет сглаживания краёв, MSAA, градиентов, обводок, масок или world-преобразований. Временный буфер размером с активное назначение; это не заявка на аппаратную производительность. Точные предикаты почти вырожденных фигур не сертифицированы.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_BitmapPaint` | struct | [include/flashvm/bitmap_paint.h:10](../include/flashvm/bitmap_paint.h#L10) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:98](../include/flashvm/graphics_mesh.h#L98) |
| `FVM_GRAPHICS_MESH_MAX_RASTER_WORK` | macro / define | [include/flashvm/graphics_mesh.h:21](../include/flashvm/graphics_mesh.h#L21) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
