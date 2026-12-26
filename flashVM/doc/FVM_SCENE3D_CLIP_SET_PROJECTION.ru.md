# fvm_scene3d_clip_set_projection

[English](FVM_SCENE3D_CLIP_SET_PROJECTION.md) · [Справочник](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) · [Урок C89](../examples/embedding/scene3d_projection/README.ru.md)

## Установить или удалить локальную камеру

Проверяет, затем копирует камеру целиком в управляемое состояние клипа. Входной указатель не сохраняется. NULL удаляет камеру обычного клипа или восстанавливает неявную камеру Stage/корня. Успех запрашивает вывод, но растеризатор по-прежнему использует affine.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_projection(FVM_Context *context, FVM_Object *clip,
                                                   const FVM_Scene3DProjection *projection);
```

[Объявление](../include/flashvm/scene3d.h#L299) · [Реализация](../src/capi/scene3d_projection.cpp#L220)

Библиотека FlashVM, с 0.2514, ABI C89; без графического backend.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст, только поток-владелец. |
| clip | Удерживаемый нативный клип или Stage контекста. |
| projection | Заимствованные конечные параметры или NULL для удаления/сброса. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует полную копию. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет неверную/чужую цель или камеру. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) сохраняет прежнюю камеру и запрос вывода. Частичное присваивание исключено.

## Владение, потоки и пример

Вызывающий удерживает клип до возврата; входную память затем можно освободить. Нативный барьер; без гостевого callback. Пример: задать центр, изменить входную память и прочитать неизменный сохранённый центр.

## См. также

[projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md) · [projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md) · [clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md) · [clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md) · [проекция точки](FVM_SCENE3D_PROJECT.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../include/flashvm/scene3d.h#L315) |
| `FVM_Scene3DProjection` | struct | [include/flashvm/scene3d.h:39](../include/flashvm/scene3d.h#L39) |
<!-- source-links:end -->
