# fvm_scene3d_clip_get_translation

[English](FVM_SCENE3D_CLIP_GET_TRANSLATION.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_translation(FVM_Context *context, FVM_Object *clip,
                                         unsigned int axis, double *out);
```

[Объявление](../include/flashvm/scene3d.h#L199) · [Реализация](../src/capi/scene3d_clip.cpp#L143)

ABI C89, с 0.2512. Общая операция интерпретатора, JIT и C-хоста.

## Назначение

Читает координату локального переноса в пикселях из заданной пространственной позы. При отсутствии позы чтение Z возвращает 0 без перехода в 3D, чтение X/Y возвращает FVM_NOT_FOUND для прежнего пути 2D.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | FVM_SCENE3D_AXIS_X, FVM_SCENE3D_AXIS_Y или FVM_SCENE3D_AXIS_Z. |
| out | Указатель на доступный для записи double. При ошибке значение сохраняется. |

- FVM_OK: результат записан в out.
- FVM_NOT_FOUND: X/Y и нет локальной пространственной позы; используется прежняя affine-реализация.
- FVM_INVALID_ARGUMENT: неверный указатель, ось, тип, контекст или фаза жизни.
- FVM_OUT_OF_MEMORY: отказ выделения памяти при внутреннем поиске; out не изменяется.

Чтение не создаёт живую привязку, не запрашивает вывод и не проецирует точку.

## Пример

```c
double z;
FVM_Result status = fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_Z, &z);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[Свойства AS3](AVM2_DISPLAYOBJECT_Z.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)
