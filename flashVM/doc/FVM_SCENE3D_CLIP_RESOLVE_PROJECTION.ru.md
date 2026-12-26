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

[Объявление](../include/flashvm/scene3d.h#L311) · [Реализация](../src/capi/scene3d_projection.cpp#L258)

Библиотека FlashVM, с 0.2514, ABI C89; без графического backend.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст, только поток-владелец. |
| clip | Удерживаемый нативный клип или Stage контекста. |
| out | Доступная для записи числовая запись вызывающего. |
| width | Доступный для записи double, не пересекается с out. |

## Результат и ошибки

`FVM_OK` записывает найденную запись и ширину. `FVM_NOT_FOUND` — отдельная цепочка без камеры. `FVM_INVALID_ARGUMENT` — неверный, циклический, слишком длинный обход или чужой клип. `FVM_OUT_OF_MEMORY` — отказ выделения при поиске. Оба выхода при ошибке прежние.

## Владение, потоки и пример

Вызывающий удерживает исходный клип; обход предков использует нативные управляемые ссылки и барьер без callback скрипта. Числовые выходы могут пережить контекст. Для проекции точки пока отдельно нужны перевод координат и мировая матрица.

## См. также

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).
