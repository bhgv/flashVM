# fvm_scene3d_unproject

[English](FVM_SCENE3D_UNPROJECT.md) · [Руководство](SCENE3D_MATH.ru.md) · [Исполняемый урок](../examples/embedding/scene3d_pick/README.ru.md)

## Восстановление точки локальной плоскости

Пересекает луч из глаза через пиксель сцены (x,y) с преобразованной плоскостью z=0. Находит локальные x и y из уравнений до перспективного деления. Эти координаты пригодны для будущей проверки попадания, но функция не определяет, закрашена ли точка объектом.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_unproject(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                         double x, double y, double *out_x, double *out_y);
```

[Объявление](../include/flashvm/scene3d.h#L84) · [Реализация](../src/capi/scene3d.cpp#L122)

Компонент: библиотека FlashVM (C ABI C89, реализация C++98). Доступна с 0.2507, включая minimal.defs. Контекст VM и графический бэкенд не нужны. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `world` | Конечная инициализированная [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) из локальной плоскости в мировую систему. |
| `camera` | Инициализированная [`FVM_Scene3DCamera`](../include/flashvm/scene3d.h#L29): конечный центр x/y и конечное положительное фокусное расстояние, всё в пикселях. |
| `x, y` | Конечные double координаты пикселя сцены, в том числе за границами области вывода. |
| `out_x, out_y` | Разные ненулевые указатели на доступные для записи double для локальных координат в пикселях на z=0. Могут совпадать с полями камеры. |

## Результат и ошибки

Успех — [`FVM_OK`](../include/flashvm/flashvm.h#L44). Возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при недопустимых указателях или камере, неконечном входе или результате, вырожденной плоскости, плоскости через глаз, вырожденном или численно неустойчивом пересечении либо пересечении в глазу или за ним. Обратимость всей матрицы 4x4 не обязательна: нулевой масштаб по Z может сохранить обратимую локальную плоскость XY. При отказе выходы целиком неизменны. Перед чтением результата проверьте код возврата.

## Владение, потоки и время жизни

Входы заимствуются до возврата функции, выходы принадлежат вызывающему. Выделения памяти, GC, callback, ожидания событий и удержания указателей нет. Вызовы с независимыми данными допустимы из нескольких потоков; изменение общей памяти синхронизирует вызывающий. Функция не реализует отмену.

## Пример и ограничения

В уроке unproject получает ранее спроецированный пиксель с той же мировой матрицей и камерой. Получается (25,10) в пределах числового допуска.

См. [полный C89-урок](../examples/embedding/scene3d_pick/README.ru.md) с командами сборки и проверяемым выводом. Это числовой ABI; связь с DisplayObject, реальный вывод и диспетчеризация ввода пока отсутствуют.

## См. также

[from_affine](FVM_SCENE3D_FROM_AFFINE.ru.md) · [compose](FVM_SCENE3D_COMPOSE.ru.md) · [relative](FVM_SCENE3D_RELATIVE.ru.md) · [project](FVM_SCENE3D_PROJECT.ru.md)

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
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
