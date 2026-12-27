# C ABI перспективной заливки

[English](FVM_PROJECTIVE_PAINT.md) · [Урок C89](../examples/embedding/projective_paint/README.ru.md) · [Урок AS3](../examples/actionscript/swf10_projective_paint/README.ru.md)

[Открытый заголовок](../include/flashvm/projective_paint.h) · [Обратное отображение](../src/capi/projective_paint.cpp) · [Независимый тест](../tests/projective_paint.cpp)

```c
FVM_Result fvm_projective_paint_map_prepare(
    const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device, double near_depth,
    FVM_ProjectivePaintMap *out);
FVM_Result fvm_projective_paint_map_sample(
    const FVM_ProjectivePaintMap *map, double x, double y,
    double *local_x, double *local_y);
FVM_Result fvm_path_draw_projective_bitmap(
    const FVM_Path *path, FVM_RasterSurface *target,
    const FVM_BitmapPaint *paint, const FVM_ProjectivePaintMap *map,
    int offset_x, int offset_y, int even_odd, int antialias);
FVM_Result fvm_path_draw_projective_gradient(
    const FVM_Path *path, FVM_RasterSurface *target,
    const FVM_Gradient *paint, const FVM_ProjectivePaintMap *map,
    int offset_x, int offset_y, int even_odd, unsigned spread,
    unsigned interpolation, double focal, int antialias);
```

## Карта, контур и заливка

Подготовить численную карту по тем же копиям world/camera/device, что использует [проекция контура заливки](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md). Карта — обратное однородное преобразование по значению, а не графический ресурс. Выделение памяти, VM, callback и JIT не нужны. Реализация нормирует три строки общим числом и вычисляет проверенные дополнения/определитель. Каждая точка выбирается по обратной гомографии; положительная глубина не меньше near_depth. Локальные x/y в пределах ±1 000 000 пикселей.

| Аргумент | Контракт |
|---|---|
| world, camera, stage_to_device | Заимствованные конечные снимки мировой матрицы, камеры с положительным фокусом и affine хоста. |
| near_depth | Конечный положительный порог нормированной однородной глубины; тот же порог при проекции контура. |
| out, map | Подготовленный результат/копия; без удерживаемых указателей. Не редактировать коэффициенты. |
| x, y, local_x, local_y | Точка устройства и два разных локальных выхода. Ошибка сохраняет выходы. |
| path | Уже спроецированный/отсечённый контур в пикселях устройства. При replay плитки сдвинуть в target. |
| target | Заимствованный RGBA-растр, до 4096 × 4096 с проверенным stride. |
| paint | Прежний дескриптор bitmap или градиента. Матрица переводит пиксели источника или нормированные координаты градиента в локальные пиксели, **не в пиксели устройства**. |
| offset_x, offset_y | Знаковое начало target в исходном устройстве; для обрезки в (20, 10) передать 20, 10 и сдвинуть контур на (−20, −10). |
| even_odd, antialias | 0/1 правила заливки и локального AA. |
| spread, interpolation, focal | Прежние селекторы [градиента](FOCAL_GRADIENTS.ru.md), включая фокальную радиальную выборку. |

## Результаты и пределы

Подготовка возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) для конечной невырожденной карты, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при вырожденной/численно сингулярной проекции, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном вводе или непредставимых коэффициентах. Выборка возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) для скрытых/горизонтных/внедопустимых точек, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для неверных значений или указателей, [FVM_OK](../include/flashvm/flashvm.h#L44) при успехе.

Растровые вызовы сохраняют проверку affine-стилей, фильтрацию с учётом альфы и правила покрытия. Обратная точка вне видимой области прозрачна; выборка центра пикселя предшествует композиции маски. Ошибки подготовки не меняют target; headless-сборки возвращают [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) для растра, но предоставляют численный API. Bitmap sampler готовит выборки до записи target, сохраняя aliasing. Независимая запись копирует карту, стиль и пиксели (или ссылку на deferred-источник); affine-кэш не применяется к перспективным заливкам.

Это обычные заливки штатной сцены SWF10, включая [покрытие обводок normal](FVM_PATH_STROKE_OUTLINE.ru.md), но не экранозависимые обводки, локальный базис BitmapData.draw, явный UVT градиента или Stage3D. Политика проекции и выборка центра пикселя не утверждают полное совпадение AA/near plane физического Flash Player.

DisplayObject.filters и cacheAsBitmap обращаются к общему нативному
состоянию эффектов, а не к свойству, зависящему от прототипов AVM1.
Списки фильтров копируются при присваивании и читаются отдельным массивом.

Для обратных проекций или областей выборки с маской используйте [C API отображаемых интервалов](FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.ru.md); скрытые отсчёты продвигают интервал без исполнения PBJ и чтения текстур.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_BitmapPaint` | struct | [include/flashvm/bitmap_paint.h:10](../include/flashvm/bitmap_paint.h#L10) |
| `FVM_Gradient` | struct | [include/flashvm/gradient.h:48](../include/flashvm/gradient.h#L48) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:34](../src/capi/path_c.cpp#L34) |
| `fvm_path_draw_projective_bitmap` | function | [include/flashvm/projective_paint.h:53](../include/flashvm/projective_paint.h#L53) |
| `fvm_path_draw_projective_gradient` | function | [include/flashvm/projective_paint.h:58](../include/flashvm/projective_paint.h#L58) |
| `fvm_projective_paint_map_prepare` | function | [include/flashvm/projective_paint.h:33](../include/flashvm/projective_paint.h#L33) |
| `fvm_projective_paint_map_sample` | function | [include/flashvm/projective_paint.h:41](../include/flashvm/projective_paint.h#L41) |
| `FVM_ProjectivePaintMap` | struct | [include/flashvm/projective_paint.h:20](../include/flashvm/projective_paint.h#L20) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
