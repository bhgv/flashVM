# fvm_scene3d_project_fill_path_device

[English](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md) · [Числовой API пути](FVM_SCENE3D_PROJECT_FILL_PATH.ru.md) · [Урок C89](../examples/embedding/scene3d_path_device/README.ru.md)

## Назначение

Применить преобразование хоста после перспективной проекции, но выразить его в однородных числителях до отсечения и разбиения. Порог глубины сохраняется, а допуск кривых и viewport задаются в координатах устройства. Обратимость affine не требуется.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project_fill_path_device(
    const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device, const FVM_Path *local,
    const FVM_PathBounds *viewport, double near_depth,
    double tolerance, unsigned long max_work, FVM_Path **out);
```

[Объявление](../include/flashvm/scene3d.h#L580) · [C-реализация](../src/capi/scene3d.cpp#L254) · [Регрессия](../tests/avm2_scene3d_path.cpp)

## Параметры и результат

Всё как у [fvm_scene3d_project_fill_path](FVM_SCENE3D_PROJECT_FILL_PATH.ru.md), кроме:

| Параметр | Контракт |
|---|---|
| stage_to_device | Ненулевой указатель на конечную [FVM_Affine](../include/flashvm/path.h#L39), применяемую после камеры. |
| viewport | Границы в координатах устройства, внутри допустимого диапазона [FVM_Path](../src/capi/path_c.cpp#L33). |
| tolerance | Допуск кривых в единицах устройства. |

Если исходные числители X,Y и знаменатель d, результирующие X' = xx*X + xy*Y + x0*d, Y' = yx*X + yy*Y + y0*d. d сохраняется. При успехе новый путь принадлежит вызывающему; при ошибке out неизменен. Коды результата, ограничение работы, приближение кривых и правило заливки те же, что в базовом API.

C89 ABI, ядро C++98. Не требует VM-контекста или графического устройства. Используется [рендерингом одноцветной заливки](AVM2_SPATIAL_RENDER.ru.md) сцены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../include/flashvm/scene3d.h#L565) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../include/flashvm/scene3d.h#L580) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
