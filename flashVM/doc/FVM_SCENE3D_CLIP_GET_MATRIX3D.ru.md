# fvm_scene3d_clip_get_matrix3d

[English](FVM_SCENE3D_CLIP_GET_MATRIX3D.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_matrix3d(FVM_Context *context, FVM_Object *clip,
                                       FVM_Object **out);
```

[Declaration / Объявление](../include/flashvm/scene3d.h#L165) · [Implementation / Реализация](../src/capi/scene3d_clip_binding.cpp#L332)

C89 ABI с FlashVM 0.2511; графический backend не требуется.

## Назначение

Прочитать тот же управляемый Matrix3D из нативного клипа. Числовая копия
становится живой при первом успешном чтении без изменения прежней affine.
Возвращается заимствованный указатель, не копия. Числовой get_pose
по-прежнему копирует 16 коэффициентов без установления владения.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст, поток-владелец. |
| clip | Удерживаемый нативный клип context. |
| out | Доступный для записи результат, не изменяется при отказе или отсутствии. |

- [FVM_OK](../include/flashvm/flashvm.h#L44): *out — живой объект; следующие вызовы дают тот же объект до замены.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): пространственной позы нет.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный указатель, тип/контекст, фаза GC или несогласованное состояние.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): отказ внутреннего выделения.

Нет ожидания устройства, callback скрипта и запроса вывода. Клип удерживает
матрицу, матрица удерживает клип вплоть до отвязки. Удерживайте возвращённую
ссылку через pin до потери клипа или сборки; все ссылки локальны контексту.

## Пример

```c
FVM_Object *matrix = 0;
FVM_Result status = fvm_scene3d_clip_get_matrix3d(context, clip, &matrix);
if (status == FVM_OK) {
    /* Использовать matrix в этом потоке, пока clip удерживает её. */
}
```

[Свойство AS3](AVM2_TRANSFORM_MATRIX3D.ru.md) ·
[Числовая копия](FVM_SCENE3D_CLIP_GET_POSE.ru.md)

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
| `fvm_scene3d_clip_get_matrix3d` | function | [include/flashvm/scene3d.h:165](../include/flashvm/scene3d.h#L165) |
<!-- source-links:end -->
