# Проекция покрытия экранной обводки

[English](FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.md) · [API оси](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.ru.md) · [Локальная обводка](FVM_PATH_STROKE_OUTLINE.ru.md) · [Урок C89](../examples/embedding/stroke_outline/README.ru.md)

Этот независимый от контекста C ABI строит экранную обводку положительной ширины, включая hairline в один пиксель. Он расширяет viewport на вылет торцов и стыков, проецирует ось, затем разворачивает перо. Один построитель покрытия используется для пространственного рисования и hit test по форме.

## Объявление

```c
FVM_Result fvm_scene3d_screen_stroke_outline_device(
    const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device,
    const FVM_Path *local,
    const FVM_PathBounds *viewport,
    double width,
    unsigned start_cap,
    unsigned end_cap,
    unsigned join,
    double miter_limit,
    FVM_Path **out);
```

| Аргумент | Назначение |
|---|---|
| world, camera | Конечная матрица из локальных координат в мировые, положительный фокус. |
| stage_to_device | Конечное affine-преобразование хоста; единичное для логического hit test сцены. |
| local | Заимствованная корректная ось, не изменяется. |
| viewport | Прямоугольник устройства положительных размеров, в том числе после расширения в ограниченном диапазоне ±1 000 000. |
| width | Положительная ширина до 4096 пикселей устройства; 1 для hairline. |
| start_cap, end_cap, join, miter_limit | Селекторы и пределы [fvm_path_stroke_outline](FVM_PATH_STROKE_OUTLINE.ru.md). |
| out | Записываемый дескриптор; при успехе путь собственный, при ошибке неизменен. |

Фиксированные политики: нормированная near depth 1e-6, допуск проекции кривой 1/8 пикселя, допуск покрытия 1/32 пикселя, ограниченные бюджеты обоих этапов. Возвращаемые полигоны заливаются по правилу nonzero (не обводятся повторно). Покрытие может выходить за исходный viewport. Освобождать через [fvm_path_destroy](../include/flashvm/path.h#L64).

[FVM_OK](../include/flashvm/flashvm.h#L44) может вернуть пустое покрытие; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный вход или ненадёжная арифметика, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — предел работы/точности, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — ошибка выделения. Нет VM, callback и raster backend. Заимствованные входы нельзя менять одновременно с вызовом.

Для hit test используйте единичное преобразование сцены, небольшой положительный viewport вокруг точки и [fvm_path_hit_test](../include/flashvm/path.h#L103) с нулевой шириной и правилом nonzero. При масштабировании хоста физическое покрытие может отличаться от логических пикселей сцены. Торцы на near plane, одноосевые режимы, pixelHinting, точное AA и соответствие Flash Player не сертифицированы.

[Реализация](../src/capi/scene3d_centerline.cpp) · [Численный тест](../tests/avm2_scene3d_path.cpp) · [Фикстура AS3 SWF](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../include/flashvm/path.h#L64) |
| `fvm_path_hit_test` | function | [include/flashvm/path.h:103](../include/flashvm/path.h#L103) |
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../include/flashvm/stroke_outline.h#L48) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_screen_stroke_outline_device` | function | [include/flashvm/scene3d.h:620](../include/flashvm/scene3d.h#L620) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
