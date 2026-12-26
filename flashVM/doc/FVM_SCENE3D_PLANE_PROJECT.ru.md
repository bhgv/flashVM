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

FVM_OK при успехе; FVM_INVALID_ARGUMENT при неверных входах, совпавших выходах, нечисловых выражениях, точке в глазу/за ним или численно слишком близкой к нему. При отказе выходы неизменны. Проверяйте код возврата.

## Владение, потоки и время жизни

Память входов заимствуется только на время вызова; выходы хранятся у вызывающего. Нет контекста, выделения, GC, callback, ожидания событий или сохранённых указателей. Независимые копии допускают одновременные вызовы; изменение общей памяти синхронизирует вызывающий.

## Ограничения и пример

Поддерживается только локальная z=0. Для произвольной локальной xyz-точки использовать fvm_scene3d_project. Это проекция, а не отсечение областью вывода или растеризация. См. полный урок с командами сборки и проверяемым выводом. [main.c](../examples/embedding/scene3d_plane/main.c)

## См. также

[fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.ru.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.ru.md) · [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.ru.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.ru.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.ru.md).
