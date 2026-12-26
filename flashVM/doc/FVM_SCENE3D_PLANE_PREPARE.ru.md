# fvm_scene3d_plane_prepare

[English](FVM_SCENE3D_PLANE_PREPARE.md) · [Руководство](SCENE3D_MATH.ru.md) · [Урок C89](../examples/embedding/scene3d_plane/README.ru.md)

## Подготовить числовые строки проекции для многократных запросов плоскости.

По конечной локально-мировой матрице и камере выбрать столбцы 0, 4 и 12 (локальная z=0). Коэффициенты строк: U=X+camera.x*Z/focal, V=Y+camera.y*Z/focal, scaled_z=Z/focal, W. Координаты сцены: U/(W+scaled_z), V/(W+scaled_z). Это независимые коэффициенты double; исходные матрицы — binary32. Подготовка отклоняет плоскость через глаз либо вырожденную площадь по тому же критерию, что и исходный обратный расчёт точки. Сжатая локальная ось Z допустима.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_prepare(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, FVM_Scene3DPlane *out);
```

[Объявление](../include/flashvm/scene3d.h#L390) · [Реализация](../src/capi/scene3d.cpp#L142) · [Структура плоскости](../include/flashvm/scene3d.h#L375)

Компонент: библиотека FlashVM, C89 ABI, реализация C++98, с 0.2517. Поддержка без контекста и графического backend, включая minimal.defs. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `world` | Ненулевая конечная инициализированная локально-мировая матрица. |
| `camera` | Ненулевая камера с конечными x/y и конечным положительным фокусом в пикселях. |
| `out` | Ненулевая доступная для записи [FVM_Scene3DPlane](../include/flashvm/scene3d.h#L375), инициализируется при успехе. |

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44) при успехе; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном указателе, нечисловых коэффициентах/камере или результате, вырожденной площади либо плоскости через глаз. При отказе выходы неизменны. Проверяйте код возврата.

## Владение, потоки и время жизни

Память входов заимствуется только на время вызова; выходы хранятся у вызывающего. Нет контекста, выделения, GC, callback, ожидания событий или сохранённых указателей. Независимые копии допускают одновременные вызовы; изменение общей памяти синхронизирует вызывающий.

## Ограничения и пример

Не изменять подготовленные строки; подготовить заново после смены world или camera. Подготовка не проверяет конкретный луч или точку и не гарантирует видимость всего объекта. См. полный урок с командами сборки и проверяемым выводом. [main.c](../examples/embedding/scene3d_plane/main.c)

## См. также

[fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.ru.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.ru.md) · [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.ru.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.ru.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.ru.md).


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
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
