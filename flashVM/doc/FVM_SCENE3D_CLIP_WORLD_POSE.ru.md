# fvm_scene3d_clip_world_pose

[English](FVM_SCENE3D_CLIP_WORLD_POSE.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)

## Композиция мировой позы живого дерева

Обходит реальные нативные ссылки на родителей от clip, умножая локальные преобразования в порядке родитель * потомок. Заданная пространственная матрица заменяет affine узла; при отсутствии позы используется прежняя affine. Учитывает смещение содержимого каждого scrollRect в локальных координатах узла. Возвращает однородную матрицу без камеры и отсечения.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_world_pose(FVM_Context *context, FVM_Object *clip,
                                             FVM_Scene3DMatrix *out, int *has_pose);
```

[Объявление](../include/flashvm/scene3d.h#L121) · [Реализация](../src/capi/scene3d_clip.cpp#L303)

Библиотека FlashVM, начиная с 0.2508, ABI C89; специальный графический бэкенд не нужен.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой ненулевой [`FVM_Context`](../src/core/runtime.hpp#L373) потока-владельца. |
| clip | Живой удерживаемый нативный клип того же контекста. |
| out | Доступная для записи [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) для составного преобразования binary32. |
| has_pose | Доступный для записи int отдельно от out. Получает 1 при явной позе хотя бы одного посещённого узла, иначе 0. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует оба выхода. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверные/чужие указатели или цепочка, превышение глубины (1024 узла), циклы, неконечный результат или переполнение. Передаются [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) и ошибки обычного affine-приведения свойств, включая [`FVM_EXCEPTION`](../include/flashvm/flashvm.h#L50). При отказе оба выхода прежние; побочные эффекты callback скрипта не откатываются.

## Владение, потоки и время жизни

Вызывающий удерживает живой clip на время вызова и пока использует указатель. Эти функции не допускают вызовы из чужого потока. Нативный барьер защищает управляемые объекты внутри вызова. Выходы — копии вызывающего. Чтение обычного аффинного узла может вызвать код приведения свойств или внутреннее выделение памяти, поэтому при повторном входе и изменении графа это не неизменяемый снимок. Явного ожидания устройства нет. Нативный барьер предотвращает сборку во время обхода.

## Пример и ограничения

Урок читает потомка перемещённого пространственного родителя, проецирует точку, удаляет позу родителя и повторяет запрос. Для применения камеры используйте числовой API. При нулевом флаге вызывающий может выбрать прежний аффинный путь двойной точности.

Независимый числовой API не меняет affine прежнего вывода или ввод. Начиная с 0.2509, [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) читает эту позу, а [set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) синхронизирует XY. Полное поведение Stage и сериализация позы остаются открытыми.

## См. также

[set_pose](FVM_SCENE3D_CLIP_SET_POSE.ru.md) · [get_pose](FVM_SCENE3D_CLIP_GET_POSE.ru.md)

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация, границы и hit testing пока не включены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_EXCEPTION` | enum constant | [include/flashvm/flashvm.h:50](../include/flashvm/flashvm.h#L50) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
