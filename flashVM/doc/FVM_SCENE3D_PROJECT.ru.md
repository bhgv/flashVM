# fvm_scene3d_project

[English](FVM_SCENE3D_PROJECT.md) · [Руководство](SCENE3D_MATH.ru.md) · [Исполняемый урок](../examples/embedding/scene3d_pick/README.ru.md)

## Проекция локальной точки в пиксели сцены

Преобразует точку (x,y,z,1) матрицей world, затем применяет центрированную перспективную камеру. Для однородных (X,Y,Z,W) делитель равен W+Z/focal. Точка в глазу или за ним, включая численно неразличимое расстояние до глаза, отклоняется. Отсечения по границам области вывода нет.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                       double x, double y, double z, double *out_x, double *out_y);
```

[Объявление](../include/flashvm/scene3d.h#L72) · [Реализация](../src/capi/scene3d.cpp#L107)

Компонент: библиотека FlashVM (C ABI C89, реализация C++98). Доступна с 0.2507, включая minimal.defs. Контекст VM и графический бэкенд не нужны. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `world` | Конечная инициализированная [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) из локальной в мировую систему. |
| `camera` | Инициализированная [`FVM_Scene3DCamera`](../include/flashvm/scene3d.h#L29): центр x/y в пикселях сцены, конечное положительное фокусное расстояние в пикселях. |
| `x, y, z` | Конечные координаты локальной точки double в пикселях. |
| `out_x, out_y` | Разные ненулевые указатели на доступные для записи double, принимающие пиксели сцены. Допускается запись в поле камеры: перед записью камера копируется. |

## Результат и ошибки

Успех — [`FVM_OK`](../include/flashvm/flashvm.h#L44). Возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверных указателях или совпадении выходов, недопустимой камере или точке, неконечных коэффициентах или результате, точке в глазу или за ним. Видимые точки за пределами сцены допустимы. При отказе выходы целиком неизменны. Перед чтением результата проверьте код возврата.

## Владение, потоки и время жизни

Входы заимствуются до возврата функции, выходы принадлежат вызывающему. Выделения памяти, GC, callback, ожидания событий и удержания указателей нет. Вызовы с независимыми данными допустимы из нескольких потоков; изменение общей памяти синхронизирует вызывающий. Функция не реализует отмену.

## Пример и ограничения

Урок проецирует (25,10,0) на наклонной плоскости и получает примерно (58.333,38.889). Для прямой проекции обратимость матрицы не требуется.

См. [полный C89-урок](../examples/embedding/scene3d_pick/README.ru.md) с командами сборки и проверяемым выводом. Это числовой ABI; связь с DisplayObject, реальный вывод и диспетчеризация ввода пока отсутствуют.

## См. также

[from_affine](FVM_SCENE3D_FROM_AFFINE.ru.md) · [compose](FVM_SCENE3D_COMPOSE.ru.md) · [relative](FVM_SCENE3D_RELATIVE.ru.md) · [unproject](FVM_SCENE3D_UNPROJECT.ru.md)

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация, границы и hit testing пока не включены.


С 0.2517 для многократных запросов локальной плоскости z=0 доступны [подготовленная проекция](FVM_SCENE3D_PLANE_PREPARE.ru.md), [отображение](FVM_SCENE3D_PLANE_PROJECT.ru.md), [обратный луч](FVM_SCENE3D_PLANE_UNPROJECT.ru.md) и [границы прямоугольника](FVM_SCENE3D_PLANE_BOUNDS.ru.md). Исходный порядок вычисления этого API не изменён.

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
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
