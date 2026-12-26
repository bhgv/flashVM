# fvm_scene3d_plane_unproject

[English](FVM_SCENE3D_PLANE_UNPROJECT.md) · [Руководство](SCENE3D_MATH.ru.md) · [Урок C89](../examples/embedding/scene3d_plane/README.ru.md)

## Пересечь луч сцены с подготовленной локальной плоскостью.

Подставить x,y сцены в U-x*depth=0 и V-y*depth=0. Нормировать и решить два линейных уравнения, затем проверить найденную локальную точку тем же критерием видимости, что plane_project. Обращение всей матрицы 4x4 не требуется.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_unproject(const FVM_Scene3DPlane *plane, double x, double y,
    double *out_x, double *out_y);
```

[Объявление](../include/flashvm/scene3d.h#L411) · [Реализация](../src/capi/scene3d.cpp#L169) · [Структура плоскости](../include/flashvm/scene3d.h#L375)

Компонент: библиотека FlashVM, C89 ABI, реализация C++98, с 0.2517. Поддержка без контекста и графического backend, включая minimal.defs. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `plane` | Ненулевая ранее подготовленная и не изменённая копия. |
| `x, y` | Конечные координаты сцены в пикселях. |
| `out_x, out_y` | Разные ненулевые доступные для записи double для локальных пикселей. |

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44) при успехе; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверных данных, совпавших выходах, параллельных/численно вырожденных лучах или нечисловых/скрытых пересечениях. При отказе выходы неизменны. Проверяйте код возврата.

## Владение, потоки и время жизни

Память входов заимствуется только на время вызова; выходы хранятся у вызывающего. Нет контекста, выделения, GC, callback, ожидания событий или сохранённых указателей. Независимые копии допускают одновременные вызовы; изменение общей памяти синхронизирует вызывающий.

## Ограничения и пример

Возвращается точка бесконечной плоскости; для конечного прямоугольника или фигуры нужна отдельная проверка попадания. Округление может отличаться от исходного API точки. См. полный урок с командами сборки и проверяемым выводом. [main.c](../examples/embedding/scene3d_plane/main.c)

## См. также

[fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.ru.md) · [fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.ru.md) · [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.ru.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.ru.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.ru.md).


С 0.2518 [пространственное попадание в форму](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) использует [общий C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) и подготовленную плоскость. Поддержаны заливки, обычная обводка, проверки масок и scrollRect. Точные пространственные границы, экранозависимые обводки, перспектива растра и реальный ввод остаются открытыми.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_plane_bounds` | function | [include/flashvm/scene3d.h:427](../include/flashvm/scene3d.h#L427) |
| `fvm_scene3d_plane_prepare` | function | [include/flashvm/scene3d.h:390](../include/flashvm/scene3d.h#L390) |
| `fvm_scene3d_plane_project` | function | [include/flashvm/scene3d.h:401](../include/flashvm/scene3d.h#L401) |
| `fvm_scene3d_plane_unproject` | function | [include/flashvm/scene3d.h:411](../include/flashvm/scene3d.h#L411) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
