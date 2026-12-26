# fvm_scene3d_clip_subtree_projection_state

[English](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md) · [Геометрия нативных клипов](SCENE3D_CLIP.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_subtree_projection_state(
    FVM_Context *context, FVM_Object *clip, FVM_Object *root,
    int require_pose, FVM_Scene3DMatrix *world, FVM_Scene3DCamera *camera);
```

[Объявление](../include/flashvm/scene3d.h#L640) · [Реализация](../src/capi/scene3d_clip.cpp#L372)

Библиотека FlashVM, C ABI для C89. Окно и GPU не нужны. Вызов предназначен для случая, когда вывод начинается с корня рисования, а не со Stage, например при AVM2 BitmapData.draw.

## Параметры и действие

| Параметр | Контракт |
|---|---|
| context | Живой контекст-владелец; вызов в его потоке. |
| clip | Удерживаемый нативный клип или Stage, содержимое которого проецируется. |
| root | Удерживаемый клип или Stage, совпадающий с clip или являющийся его реальным нативным предком; не прототип. |
| require_pose | 1: требуется явная пространственная поза строго ниже root; 0: допускается и плоское поддерево. |
| world | Память вызывающего для однородной матрицы binary32 по столбцам. |
| camera | Память вызывающего для камеры с центром и фокусом в логических пикселях вывода; не пересекается с world. |

Вызов композирует позы потомков в направлении root, сохраняя сдвиги содержимого scrollRect (включая root). Собственная affine или Matrix3D корня и все внешние предки исключены. Обращать матрицу root не нужно, даже если она вырождена. Используется ближайшая локальная камера на пути clip…root включительно. Если камеры нет, действуют прежние правила камеры по умолчанию из [fvm_scene3d_clip_projection_state](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md); внешняя камера не используется.

## Результаты и ошибки

- [FVM_OK](../include/flashvm/flashvm.h#L44): записаны обе копии состояния.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): при require_pose=1 нет пространственной позы ниже root. Выходы неизменны, affine-геттеры не вызваны. Можно продолжить по аффинному пути.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный объект/контекст, прототип, выходной указатель, режим, цепочка предков либо неконечная матрица/проекция. Выходы неизменны.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) или ошибка свойства гостевой VM: передаётся вызывающему без частичной записи результата.

Вызывающий удерживает оба объекта. Новых объектов скрипта и авторских поз не создаётся; результаты — независимые копии значений. Нативный барьер защищает управляемые объекты во время обхода; приведение affine может вызвать гостевой код и изменить дерево. Побочные эффекты callback не откатываются. Вызов не ждёт устройства и не гарантирует неизменность дерева при повторном входе в гостевой код.

## Пример

```c
FVM_Scene3DMatrix basis;
FVM_Scene3DCamera camera;
double x, y;
FVM_Result result = fvm_scene3d_clip_subtree_projection_state(
    context, child, draw_root, 1, &basis, &camera);
if (result == FVM_OK)
{
    result = fvm_scene3d_project(&basis, &camera, 20, 10, 0, &x, &y);
}
```

[Исполняемый урок C89](../examples/embedding/scene3d_clip/README.ru.md) показывает плоский случай (NOT_FOUND) и запрос явной копии. Для координат Stage используйте [запрос проекции без ограничения корнем](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md). Для обратного отображения — [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.ru.md).

## Границы

Это геометрический запрос, а не команда растеризации: выходная affine, границы получателя и выборка пикселей не применяются. Выбор камеры при рисовании источника — текущая ограниченная реализация FlashVM, а не независимо подтверждённая семантика Flash Player. Поддержанные случаи описаны в [пространственном выводе](AVM2_SPATIAL_RENDER.ru.md) и [уроке ActionScript](../examples/actionscript/swf10_spatial_bitmap_draw/README.ru.md).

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
| `fvm_scene3d_clip_subtree_projection_state` | function | [include/flashvm/scene3d.h:640](../include/flashvm/scene3d.h#L640) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
