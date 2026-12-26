# fvm_scene3d_projection_from_focal

[English](FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) · [Справочник](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) · [Урок C89](../examples/embedding/scene3d_projection/README.ru.md)

## Преобразовать фокусное расстояние в горизонтальный угол обзора

Вычисляет angle = atan2(width/2,focal) × 360/π в градусах. Камера и клип не изменяются. Результат double; обратное преобразование через projection_to_camera округляет фокус.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_projection_from_focal(double width, double focal, double *out);
```

[Объявление](../include/flashvm/scene3d.h#L61) · [Реализация](../src/capi/scene3d_projection.cpp#L162)

Библиотека FlashVM, с 0.2514, ABI C89; без графического backend.

## Параметры

| Параметр | Контракт |
|---|---|
| width | Положительная конечная ширина в пикселях. |
| focal | Положительное конечное фокусное расстояние в пикселях. |
| out | Доступный для записи double угла. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) записывает градусы. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет null out, неверные входы или угол вне (0,180); out прежний.

## Владение, потоки и пример

Без контекста, выделения, callback и GC. Пример: ширина 500, фокус 250 дают 90 градусов.

## См. также

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) · [clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).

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
| `fvm_scene3d_projection_from_focal` | function | [include/flashvm/scene3d.h:61](../include/flashvm/scene3d.h#L61) |
<!-- source-links:end -->
