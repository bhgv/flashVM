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
| out | Доступная для записи FVM_Scene3DProjection вызывающего. |
| width | Доступный для записи double, отдельно от out. |

## Результат и ошибки

`FVM_OK` записывает оба выхода. `FVM_NOT_FOUND` — обычный клип без локальной камеры. `FVM_INVALID_ARGUMENT` — неверный/чужой клип, null или повреждённые параметры; `FVM_OUT_OF_MEMORY` — нехватка памяти при поиске. При ошибке оба выхода прежние.

## Владение, потоки и пример

Нативный барьер, без гостевого callback. Выход живёт после уничтожения контекста; запись в него не меняет клип. Политика ширины и центра описана в справке привязанной AS3-камеры.

## См. также

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).
