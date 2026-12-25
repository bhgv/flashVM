# fvm_scene3d_clip_get_matrix3d

[English](FVM_SCENE3D_CLIP_GET_MATRIX3D.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_matrix3d(FVM_Context *context, FVM_Object *clip,
                                       FVM_Object **out);
```

[Declaration / Объявление](../include/flashvm/scene3d.h#L165) · [Implementation / Реализация](../src/capi/scene3d_clip_binding.cpp#L291)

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

- FVM_OK: *out — живой объект; следующие вызовы дают тот же объект до замены.
- FVM_NOT_FOUND: пространственной позы нет.
- FVM_INVALID_ARGUMENT: неверный указатель, тип/контекст, фаза GC или несогласованное состояние.
- FVM_OUT_OF_MEMORY: отказ внутреннего выделения.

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
