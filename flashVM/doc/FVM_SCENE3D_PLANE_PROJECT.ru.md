# fvm_scene3d_plane_project

[English](FVM_SCENE3D_PLANE_PROJECT.md) · [Руководство](SCENE3D_MATH.ru.md) · [Урок C89](../examples/embedding/scene3d_plane/README.ru.md)

## Спроецировать точку подготовленной локальной плоскости.

Вычислить строки в локальных x,y. Раздельно вычислить scaled_z и W для исключения плоскости глаза с относительным допуском потери точности, затем вычислить два пикселя сцены. Конечная точка вне сцены допустима.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_project(const FVM_Scene3DPlane *plane, double x, double y,
    double *out_x, double *out_y);
```

[Объявление](../include/flashvm/scene3d.h#L401) · [Реализация](../src/capi/scene3d.cpp#L157) · [Структура плоскости](../include/flashvm/scene3d.h#L375)

Компонент: библиотека FlashVM, C89 ABI, реализация C++98, с 0.2517. Поддержка без контекста и графического backend, включая minimal.defs. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `plane` | Ненулевая ранее подготовленная и не изменённая копия. |
| `x, y` | Конечные локальные координаты в пикселях. |
| `out_x, out_y` | Разные ненулевые доступные для записи double для пикселей сцены. |

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44) при успехе; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверных входах, совпавших выходах, нечисловых выражениях, точке в глазу/за ним или численно слишком близкой к нему. При отказе выходы неизменны. Проверяйте код возврата.

## Владение, потоки и время жизни

Память входов заимствуется только на время вызова; выходы хранятся у вызывающего. Нет контекста, выделения, GC, callback, ожидания событий или сохранённых указателей. Независимые копии допускают одновременные вызовы; изменение общей памяти синхронизирует вызывающий.

## Ограничения и пример

Поддерживается только локальная z=0. Для произвольной локальной xyz-точки использовать [fvm_scene3d_project](../include/flashvm/scene3d.h#L99). Это проекция, а не отсечение областью вывода или растеризация. См. полный урок с командами сборки и проверяемым выводом. [main.c](../examples/embedding/scene3d_plane/main.c)

## См. также

[fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.ru.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.ru.md) · [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.ru.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.ru.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.ru.md).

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
