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

[Объявление](../include/flashvm/scene3d.h#L53) · [Реализация](../src/capi/scene3d_projection.cpp#L148)

Библиотека FlashVM, с 0.2514, ABI C89; без графического backend.

## Параметры

| Параметр | Контракт |
|---|---|
| projection | Ненулевая заимствованная запись: угол в градусах (0,180), конечные center_x/center_y в пикселях. |
| width | Положительная конечная горизонтальная ширина в пикселях; без неявного поиска Stage. |
| out | Доступная для записи [FVM_Scene3DCamera](../include/flashvm/scene3d.h#L29) вызывающего. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) записывает камеру целиком. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет null, неверные параметры и неположительное, непредставимое или округлившееся в ноль расстояние binary32. При отказе выход прежний.

## Владение, потоки и пример

Без контекста, выделения, callback и GC. Пример: угол 90, ширина 500, центр (12,34) дают focal 250 и тот же центр.

## См. также

[projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).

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
| `fvm_scene3d_projection_to_camera` | function | [include/flashvm/scene3d.h:53](../include/flashvm/scene3d.h#L53) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
