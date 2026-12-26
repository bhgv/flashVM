# fvm_graphics_mesh_project_device

[English](FVM_GRAPHICS_MESH_PROJECT_DEVICE.md) · [Урок C89](../examples/embedding/graphics_mesh_project/README.ru.md) · [Урок AS3](../examples/actionscript/swf10_projective_mesh/README.ru.md)

```c
FVM_Result fvm_graphics_mesh_project_device(
    const FVM_GraphicsMesh *mesh, const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, const FVM_Affine *stage_to_device,
    const FVM_PathBounds *viewport, double near_depth,
    unsigned long max_work, FVM_GraphicsMesh **out);
```

[Объявление](../include/flashvm/graphics_mesh.h) · [Реализация](../src/capi/graphics_mesh_project.cpp#L344) · [Численная и растровая регрессия](../tests/graphics_mesh_project.cpp)

Проецирует проверенный mesh после локального culling в пиксели устройства. Для вычислений не нужны VM, JIT или графический backend. При штатном выводе сцены сохранённая AS3-геометрия попадает в один нативный C API независимо от режима исполнения.

| Аргумент | Контракт |
|---|---|
| mesh | Заимствованный проверенный mesh, созданный [fvm_graphics_mesh_build](FVM_GRAPHICS_MESH_BUILD.ru.md). |
| world | Заимствованная мировая матрица в поколоночном формате Flash. |
| camera | Заимствованные центр проекции и положительное фокусное расстояние. |
| stage_to_device | Заимствованная конечная affine хоста, применяется до деления. |
| viewport | Конечный непустой прямоугольник устройства, координаты в ±1 000 000. |
| near_depth | Конечный положительный порог нормированной однородной глубины, не физическое расстояние. |
| max_work | Посещения и генерация точек, треугольники веера; 1..[FVM_GRAPHICS_MESH_MAX_PROJECT_WORK](../include/flashvm/graphics_mesh.h#L22) (4 194 304). |
| out | Получает отдельный собственный mesh; при ошибке не меняется. |

## Текстурные координаты и отсечение

Для каждой исходной вершины вычисляются однородная позиция устройства (X,Y,D) и локальные атрибуты (uT,vT,T). Для обычного UV T=1. Отсечение по D ≥ near_depth и четырём плоскостям viewport линейно интерполирует все шесть величин. После отсечения X,Y делятся на D, U=uT/T и V=vT/T, новый вес интерполяции пропорционален T/D. Все веса одного отсечённого полигона имеют общую положительную нормировку, сокращающуюся при [выборке mesh](FVM_GRAPHICS_MESH_SAMPLE.ru.md).

Отсечённый выпуклый многоугольник триангулируется в исходном порядке. ID исходного треугольника сохраняется; сгенерированные на рёбрах вершины получают индекс ULONG_MAX. Размерность текстуры результата равна трём для UV и UVT, без текстуры остаётся нулём. Локальный culling не выполняется повторно после проекции. Скрытые и вырожденные треугольники не дают геометрии. Растр top-left и интерполяция UVT используют одно вычисление рёбер; канонический порядок концов при отсечении и выборке не даёт вычислениям общего ребра в противоположных направлениях разойтись из-за округления, включая FMA.

## Результат и владение

- [FVM_OK](../include/flashvm/flashvm.h#L44): новый mesh, возможно пустой; освобождается [fvm_graphics_mesh_destroy](../include/flashvm/graphics_mesh.h#L72).
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный указатель/значение, viewport, проекция, непредставимая интерполяция или потеря веса.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): исчерпан бюджет работы/ёмкость отсечения.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): ошибка выделения или превышение предела 65 535 треугольников.

Входы можно освободить сразу после успеха. Результат передаётся [fvm_graphics_mesh_draw](FVM_GRAPHICS_MESH_DRAW.ru.md) или в [независимую запись](FVM_MOVIE_RASTER_MESH.ru.md). Это ограниченный путь обычной сцены SWF10 для явных bitmap UV/UVT, не Stage3D (см. отдельно [обычные перспективные заливки](FVM_PROJECTIVE_PAINT.ru.md)): нет z-buffer, шейдеров, гарантии точного совпадения near plane/AA исторического плеера.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../include/flashvm/graphics_mesh.h#L66) |
| `fvm_graphics_mesh_destroy` | function | [include/flashvm/graphics_mesh.h:72](../include/flashvm/graphics_mesh.h#L72) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:98](../include/flashvm/graphics_mesh.h#L98) |
| `FVM_GRAPHICS_MESH_MAX_PROJECT_WORK` | macro / define | [include/flashvm/graphics_mesh.h:22](../include/flashvm/graphics_mesh.h#L22) |
| `fvm_graphics_mesh_project_device` | function | [include/flashvm/graphics_mesh.h:121](../include/flashvm/graphics_mesh.h#L121) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
