# fvm_scene3d_clip_set_pose

[English](FVM_SCENE3D_CLIP_SET_POSE.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)

## Установка и удаление пространственной позы

Копирует пространственную матрицу в трассируемое закрытое состояние нативного клипа. Нулевой указатель matrix удаляет явную копию; следующие запросы мира используют текущую affine. Исходную матрицу можно сразу менять или уничтожить.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_pose(FVM_Context *context, FVM_Object *clip,
                                           const FVM_Scene3DMatrix *matrix);
```

[Объявление](../include/flashvm/scene3d.h#L99) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L243)

Библиотека FlashVM, начиная с 0.2508, ABI C89; специальный графический бэкенд не нужен.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой ненулевой [`FVM_Context`](../src/core/runtime.hpp#L380) потока-владельца. |
| clip | Живой удерживаемый нативный клип того же контекста. |
| matrix | Доступная для чтения [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21), все 16 коэффициентов конечны, в порядке столбцов. NULL удаляет позу; остальные аргументы обязательны. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает запись или удаление копии. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный контекст/клип, чужой объект, неконечные коэффициенты. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — отказ выделения или публикации копии. При отказе прежняя поза сохраняется. Удаление отсутствующей позы успешно.

## Владение, потоки и время жизни

Вызывающий удерживает живой clip на время вызова и пока использует указатель. Эти функции не допускают вызовы из чужого потока. Нативный барьер защищает управляемые объекты внутри вызова. Установка матрицы выделяет управляемое состояние. Удаление снимает приватную ссылку; недостижимая копия может быть собрана позднее. Нет геттера, сеттера и callback скрипта, запроса вывода или ожидания.

## Пример и ограничения

Урок задаёт глубину корня 100, затем удаляет позу нулевым указателем. Запрос мировой матрицы потомка меняет has_pose=1 на has_pose=0.

Независимый числовой API не меняет affine прежнего вывода или ввод. Начиная с 0.2509, [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) читает эту позу, а [set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) синхронизирует XY. Полное поведение Stage и сериализация позы остаются открытыми.

## См. также

[get_pose](FVM_SCENE3D_CLIP_GET_POSE.ru.md) · [world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.ru.md)


С 0.2511 успешная замена или очистка отвязывает прежнюю живую Matrix3D.
См. [живые привязки](SCENE3D_CLIP.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
