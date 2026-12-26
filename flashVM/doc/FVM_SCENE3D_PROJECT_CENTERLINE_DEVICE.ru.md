# Проекция осевой линии в пиксели устройства

[English](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.md) · [Контур обводки](FVM_PATH_STROKE_OUTLINE.ru.md) · [Пример C89](../examples/embedding/stroke_outline/README.ru.md) · [Урок AS3](../examples/actionscript/swf10_projective_stroke/README.ru.md)

Локальная обводка (normal) разворачивается в покрытие до проекции; экранная обводка сначала проецирует ось и затем строит покрытие в пикселях устройства. В отличие от заливки операция не замыкает открытый контур и не связывает части, разделённые невидимым интервалом.

## Объявление

[scene3d.h](../include/flashvm/scene3d.h#L602), статическая библиотека flashvm.

```c
FVM_Result fvm_scene3d_project_centerline_device(
    const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device,
    const FVM_Path *local,
    const FVM_PathBounds *viewport,
    double near_depth,
    double tolerance,
    unsigned long max_work,
    FVM_Path **out);
```

| Аргумент | Назначение |
|---|---|
| world | Заимствованная конечная матрица из локальных координат в мировые, локальная z=0. |
| camera | Заимствованный конечный центр проекции и положительный фокус в пикселях сцены. |
| stage_to_device | Заимствованное конечное affine-преобразование хоста после перспективного деления. |
| local | Заимствованная корректная ось с командами move, line, quadratic, cubic, close. |
| viewport | Замкнутый конечный прямоугольник устройства положительных размеров в пределах ±1 000 000 пикселей. |
| near_depth | Положительный порог нормированной однородной глубины. |
| tolerance | Конечный положительный допуск аппроксимации хордами в пикселях устройства. |
| max_work | От 1 до [FVM_SCENE3D_PROJECTED_PATH_MAX_WORK](../include/flashvm/scene3d.h#L542), ограничивает обход, разбиение, отсечение и выход. |
| out | Записываемый дескриптор результата, при ошибке неизменен. |

Используются общие с [проекцией заливки](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md) разбиение кривых и пять однородных полуплоскостей. Выдаются отдельные цепочки MOVE/LINE; явно замкнутый целиком видимый контур остаётся замкнутым, а отсечённое кольцо начинается с внешней вершины, чтобы не разрывать видимую цепочку на прежнем шве. Одиночные точки не создают линию. Отсечение выполняется до деления.

[FVM_OK](../include/flashvm/flashvm.h#L44) возвращает собственный путь (возможно, пустой), освободить [fvm_path_destroy](../include/flashvm/path.h#L64). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный вход или численно ненадёжное пересечение, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — исчерпание работы/точности, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — ошибка выделения. Нет контекста, callback, управляемых ссылок и графического SDK. Вызывающий не должен менять заимствованные входы одновременно.

Для экранной обводки расширьте область отсечения на максимальный вылет торца/стыка, затем залейте результат [fvm_path_stroke_outline](FVM_PATH_STROKE_OUTLINE.ru.md). Это не создаёт искусственные концы у видимых краёв viewport. Отсечение по глубине по-прежнему завершает цепочку. FlashVM использует этот путь для none положительной ширины и hairline (один пиксель устройства) без pixelHinting, переиспользуя обратную локальную выборку bitmap и градиента. Торец на near plane, точное AA, одноосевые режимы, hinted-линии и точность пространственного hit test экранной обводки не сертифицированы относительно Flash Player.

Готовый общий построитель покрытия и hit test: [fvm_scene3d_screen_stroke_outline_device](FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.ru.md).

[Реализация](../src/avm2/scene3d_centerline.cpp) · [Общее разбиение](../src/avm2/scene3d_path_common.hpp) · [Численный тест](../tests/avm2_scene3d_path.cpp) · [Пиксельная фикстура](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as).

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
| `fvm_path_stroke_outline` | function | [include/flashvm/stroke_outline.h:48](../include/flashvm/stroke_outline.h#L48) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_project_centerline_device` | function | [include/flashvm/scene3d.h:601](../include/flashvm/scene3d.h#L601) |
| `FVM_SCENE3D_PROJECTED_PATH_MAX_WORK` | macro / define | [include/flashvm/scene3d.h:542](../include/flashvm/scene3d.h#L542) |
| `fvm_scene3d_screen_stroke_outline_device` | function | [include/flashvm/scene3d.h:620](../include/flashvm/scene3d.h#L620) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
