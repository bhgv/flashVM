# fvm_scene3d_clip_get_projection

[English](FVM_SCENE3D_CLIP_GET_PROJECTION.md) · [Справочник](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) · [Урок C89](../examples/embedding/scene3d_projection/README.ru.md)

## Прочитать локальные параметры камеры

Копирует собственные угол и центр клипа и возвращает текущую ширину поверхности. Камера предков не ищется. Stage и корень документа контекста имеют отдельные неявные камеры. У остальных камера отсутствует до присваивания.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_projection(FVM_Context *context, FVM_Object *clip,
                                                   FVM_Scene3DProjection *out, double *width);
```

[Объявление](../include/flashvm/scene3d.h#L289) · [Реализация](../src/capi/scene3d_projection.cpp#L179)

Библиотека FlashVM, с 0.2514, ABI C89; без графического backend.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип или Stage своего контекста. |
| out | Доступная для записи [FVM_Scene3DProjection](../include/flashvm/scene3d.h#L39) вызывающего. |
| width | Доступный для записи double, отдельно от out. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) записывает оба выхода. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) — обычный клип без локальной камеры. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный/чужой клип, null или повреждённые параметры; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — нехватка памяти при поиске. При ошибке оба выхода прежние.

## Владение, потоки и пример

Нативный барьер, без гостевого callback. Выход живёт после уничтожения контекста; запись в него не меняет клип. Политика ширины и центра описана в справке привязанной AS3-камеры.

## См. также

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).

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
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:289](../include/flashvm/scene3d.h#L289) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
