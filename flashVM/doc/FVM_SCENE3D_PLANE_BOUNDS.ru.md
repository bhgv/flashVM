# fvm_scene3d_plane_bounds

[English](FVM_SCENE3D_PLANE_BOUNDS.md) · [Руководство](SCENE3D_MATH.ru.md) · [Урок C89](../examples/embedding/scene3d_plane/README.ru.md)

## Найти границы видимого локального прямоугольника на сцене.

Спроецировать все четыре угла замкнутого локального прямоугольника. Когда весь прямоугольник перед глазом, линейно-дробные координаты достигают экстремумов в углах. Все четыре проходят проверку видимости. Для прямоугольника, пересекающего глаз или численно близкого, этот вызов не может дать достоверный конечный размер без отсечения.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_bounds(const FVM_Scene3DPlane *plane,
    const FVM_PathBounds *local, FVM_PathBounds *out);
```

[Объявление](../include/flashvm/scene3d.h#L427) · [Реализация](../src/capi/scene3d.cpp#L181) · [Структура плоскости](../include/flashvm/scene3d.h#L375)

Компонент: библиотека FlashVM, C89 ABI, реализация C++98, с 0.2517. Поддержка без контекста и графического backend, включая minimal.defs. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `plane` | Ненулевая ранее подготовленная и не изменённая копия. |
| `local` | Ненулевой конечный [FVM_PathBounds](../include/flashvm/path.h#L50) (x_min <= x_max, y_min <= y_max) в локальных пикселях; нулевая ширина/высота допустима. |
| `out` | Ненулевой доступный для записи [FVM_PathBounds](../include/flashvm/path.h#L50) в пикселях сцены; может совпадать с local. |

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44) при успехе. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49), если каждый угол в глазу/за ним. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном входе, пересечении глаза, неопределённых значениях около глаза или переполнении. Все отказы оставляют результат неизменным. При отказе выходы неизменны. Проверяйте код возврата.

## Владение, потоки и время жизни

Память входов заимствуется только на время вызова; выходы хранятся у вызывающего. Нет контекста, выделения, GC, callback, ожидания событий или сохранённых указателей. Независимые копии допускают одновременные вызовы; изменение общей памяти синхронизирует вызывающий.

## Ограничения и пример

Это границы прямоугольника, а не обязательно точные границы произвольного контура, обводки, битмапа, маски или поддерева. Отсечения по краям сцены или многоугольником у глаза пока нет. См. полный урок с командами сборки и проверяемым выводом. [main.c](../examples/embedding/scene3d_plane/main.c)

## См. также

[fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.ru.md) · [fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.ru.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.ru.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.ru.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.ru.md).


Для прямого запроса, допускающего видимую вырожденную плоскость, используйте [fvm_scene3d_project_bounds](FVM_SCENE3D_PROJECT_BOUNDS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_plane_bounds` | function | [include/flashvm/scene3d.h:427](../include/flashvm/scene3d.h#L427) |
| `fvm_scene3d_plane_prepare` | function | [include/flashvm/scene3d.h:390](../include/flashvm/scene3d.h#L390) |
| `fvm_scene3d_plane_project` | function | [include/flashvm/scene3d.h:401](../include/flashvm/scene3d.h#L401) |
| `fvm_scene3d_plane_unproject` | function | [include/flashvm/scene3d.h:411](../include/flashvm/scene3d.h#L411) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_project_bounds` | function | [include/flashvm/scene3d.h:457](../include/flashvm/scene3d.h#L457) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
