# fvm_scene3d_clip_set_translation

[English](FVM_SCENE3D_CLIP_SET_TRANSLATION.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_translation(FVM_Context *context, FVM_Object *clip,
                                         unsigned int axis, double value);
```

[Объявление](../include/flashvm/scene3d.h#L215) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L389)

ABI C89, с 0.2512. Общая операция интерпретатора, JIT и C-хоста.

## Назначение

Изменяет одну координату переноса в существующей пространственной позе, сохраняя остальные 15 коэффициентов, объект Matrix3D и его привязку. Запись Z (даже 0) при отсутствии позы переводит текущую локальную affine в 3D. Запись X/Y без позы возвращает FVM_NOT_FOUND для прежнего пути 2D.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | FVM_SCENE3D_AXIS_X, FVM_SCENE3D_AXIS_Y или FVM_SCENE3D_AXIS_Z. |
| value | Конечное число в пикселях в диапазоне binary32 при активной позе или записи Z; округляется к binary32. |

- FVM_OK: поза обновлена и запрошен вывод без ожидания устройства.
- FVM_NOT_FOUND: X/Y и нет локальной пространственной позы; используется прежняя affine-реализация.
- FVM_INVALID_ARGUMENT: неверный указатель, ось, тип, контекст или фаза жизни; при пространственной записи — неконечное либо непредставимое число.
- FVM_OUT_OF_MEMORY: внутренний отказ выделения. При отказе публикации прежние поза и affine сохраняются.

При первом переходе чтение affine может вызвать преобразование свойства скриптом. После callback повторно проверяется актуальная поза. Если существует числовая копия без живой обратной связи, запись не создаёт такую связь.

## Пример

```c
FVM_Result status = fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, 125);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[Свойства AS3](AVM2_DISPLAYOBJECT_Z.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)
