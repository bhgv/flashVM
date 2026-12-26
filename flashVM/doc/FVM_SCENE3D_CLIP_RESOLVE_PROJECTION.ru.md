# fvm_scene3d_clip_resolve_projection

[English](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) · [Справочник](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) · [Урок C89](../examples/embedding/scene3d_projection/README.ru.md)

## Найти ближайшую нативную камеру

Обходит настоящие нативные связи родителей, начиная с clip. Возвращает первую локальную камеру, включая неявную у корня или Stage. Перевод координат между системой владельца камеры и клипом не выполняется.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_resolve_projection(FVM_Context *context, FVM_Object *clip,
                                                       FVM_Scene3DProjection *out, double *width);
```

[Объявление](../include/flashvm/scene3d.h#L311) · [Реализация](../src/capi/scene3d_projection.cpp#L270)

Библиотека FlashVM, с 0.2514, ABI C89; без графического backend.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст, только поток-владелец. |
| clip | Удерживаемый нативный клип или Stage контекста. |
| out | Доступная для записи числовая запись вызывающего. |
| width | Доступный для записи double, не пересекается с out. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) записывает найденную запись и ширину. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) — отдельная цепочка без камеры. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный, циклический, слишком длинный обход или чужой клип. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — отказ выделения при поиске. Оба выхода при ошибке прежние.

## Владение, потоки и пример

Вызывающий удерживает исходный клип; обход предков использует нативные управляемые ссылки и барьер без callback скрипта. Числовые выходы могут пережить контекст. Для проекции точки пока отдельно нужны перевод координат и мировая матрица.

## См. также

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация, границы и hit testing пока не включены.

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
| `fvm_scene3d_clip_resolve_projection` | function | [include/flashvm/scene3d.h:311](../include/flashvm/scene3d.h#L311) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
