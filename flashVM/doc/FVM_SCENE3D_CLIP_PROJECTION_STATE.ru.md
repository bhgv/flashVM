# fvm_scene3d_clip_projection_state

[English](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок C89](../examples/embedding/scene3d_points/README.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_projection_state(FVM_Context *context, FVM_Object *clip,
                                           int require_pose, FVM_Scene3DMatrix *world,
                                           FVM_Scene3DCamera *camera);
```

[Объявление](../include/flashvm/scene3d.h#L348) · [Реализация](../src/capi/scene3d_clip.cpp#L311)

Библиотека FlashVM, с 0.2516, ABI C89. Общая для интерпретатора и CPU JIT; GPU и окно не требуются.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст-владелец, текущий поток-владелец. |
| clip | Удерживаемый нативный клип или Stage; не прототип класса. |
| require_pose | 1: пространственный путь лишь при заданной позе клипа или предка. 0: подготовить также 2D-цепочку для явно трёхмерной точки. Остальные значения неверны. |
| world | Записываемая однородная матрица binary32, столбцы, память вызывающего. |
| camera | Записываемая камера (центр и фокус в пикселях сцены). Не пересекается с world. |

Мировая матрица учитывает нативную цепочку родителей и смещения содержимого scrollRect. Ближайшая локальная камера читается в том же обходе; отсутствие обычной камеры ведёт к предкам. Отдельная цепочка без камеры получает угол обзора по умолчанию и заданный размер сцены (500×500 без SWF). Центр задан в пикселях сцены. В режиме noScale фокус использует ширину хоста при её наличии, как у привязанных камер вне Stage.

## Результаты и ошибки

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): опубликованы оба снимка.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): при require_pose=1 нет заданных поз. Выходы прежние, геттеры affine не вызывались. Для обычных 2D-координат можно использовать точный прежний binary64 affine-путь.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверные владелец, клип, режим, цепочка родителей, нечисловая матрица или проекция. Частичной записи нет.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) или ошибка гостевого свойства: передаётся наружу, выходы прежние. Побочные эффекты приведения affine не отменяются.

Память вызывающего остаётся действительной независимо от GC. Вызывающий удерживает клип; нативный барьер исключает повторный вход сборщика. Callback может изменить дерево во время обхода; снимок не гарантирует неизменность дерева при повторном входе в скрипт. Не создаёт видимых скрипту объектов и не переводит позу в 3D. Не ждёт устройство.

## Использование

```c
FVM_Scene3DMatrix world;
FVM_Scene3DCamera camera;
double screen_x, screen_y, local_x, local_y;
FVM_Result status = fvm_scene3d_clip_projection_state(context, clip, 1, &world, &camera);
if (status == FVM_OK &&
    fvm_scene3d_project(&world, &camera, 40, -20, 0, &screen_x, &screen_y) == FVM_OK)
{
    status = fvm_scene3d_unproject(&world, &camera, screen_x, screen_y, &local_x, &local_y);
}
```

[Полный урок](../examples/embedding/scene3d_points/README.ru.md). [Проекция](FVM_SCENE3D_PROJECT.ru.md) и [обратное пересечение](FVM_SCENE3D_UNPROJECT.ru.md) проверяют конечность, отклоняют скрытое или вырожденное пересечение, не отсекают по краям сцены.

## Ограничения

Поддержка геометрических запросов: вызов не включает перспективную растеризацию, отсечение масок, границы, hit testing и маршрутизацию ввода. Камера отдельных цепочек и AS3-результат для неопределённого луча требуют независимой числовой трассы Flash. Аналитические тесты не доказывают полную совместимость Player 10.


С 0.2518 [пространственное попадание в форму](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) использует [общий C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) и подготовленную плоскость. Поддержаны заливки, обычная обводка, проверки масок и scrollRect. Точные пространственные границы, экранозависимые обводки, перспектива растра и реальный ввод остаются открытыми.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_projection_state` | function | [include/flashvm/scene3d.h:348](../include/flashvm/scene3d.h#L348) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
