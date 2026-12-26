# fvm_scene3d_projection_to_camera

[English](FVM_SCENE3D_PROJECTION_TO_CAMERA.md) · [Справочник](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) · [Урок C89](../examples/embedding/scene3d_projection/README.ru.md)

## Преобразовать заданные параметры в числовую камеру

Вычисляет focal = (width/2)/tan(field_of_view × π/360) с округлением до binary32; копирует координаты центра без преобразования. Та же арифметика используется в AS3 PerspectiveProjection.focalLength.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_projection_to_camera(const FVM_Scene3DProjection *projection,
                                                     double width, FVM_Scene3DCamera *out);
```

[Объявление](../include/flashvm/scene3d.h#L53) · [Реализация](../src/capi/scene3d_projection.cpp#L136)

Библиотека FlashVM, с 0.2514, ABI C89; без графического backend.

## Параметры

| Параметр | Контракт |
|---|---|
| projection | Ненулевая заимствованная запись: угол в градусах (0,180), конечные center_x/center_y в пикселях. |
| width | Положительная конечная горизонтальная ширина в пикселях; без неявного поиска Stage. |
| out | Доступная для записи FVM_Scene3DCamera вызывающего. |

## Результат и ошибки

`FVM_OK` записывает камеру целиком. `FVM_INVALID_ARGUMENT` отклоняет null, неверные параметры и неположительное, непредставимое или округлившееся в ноль расстояние binary32. При отказе выход прежний.

## Владение, потоки и пример

Без контекста, выделения, callback и GC. Пример: угол 90, ширина 500, центр (12,34) дают focal 250 и тот же центр.

## См. также

[projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).
