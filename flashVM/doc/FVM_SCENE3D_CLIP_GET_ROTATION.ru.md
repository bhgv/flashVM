# fvm_scene3d_clip_get_rotation

[English](FVM_SCENE3D_CLIP_GET_ROTATION.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_rotation(FVM_Context *context, FVM_Object *clip,
                                           unsigned int axis, double *out);
```

[Объявление](../include/flashvm/scene3d.h#L241) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L601)

C89 ABI с 0.2513. Общий путь для интерпретатора, JIT и хоста C.

## Назначение

Прочитать локальный угол Эйлера в градусах, в пределах [-180,180]. Для 2D-клипа X/Y дают 0 без перехода в 3D; Z даёт FVM_NOT_FOUND для прежнего поворота 2D.

Чтение не создаёт живую привязку, не запрашивает перерисовку и не вызывает гостевой код.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | `FVM_SCENE3D_AXIS_X`, `FVM_SCENE3D_AXIS_Y`, `FVM_SCENE3D_AXIS_Z`. |
| out | Доступный для записи double, при ошибке не меняется. |

- `FVM_OK`: операция выполнена.
- `FVM_NOT_FOUND`: свойство 2D, использовать прежний affine-путь.
- `FVM_INVALID_ARGUMENT`: неверный указатель, ось, владелец, состояние VM.
- `FVM_OUT_OF_MEMORY`: отказ выделения памяти; состояние прежнее.

## Пример

```c
double value;
FVM_Result status = fvm_scene3d_clip_get_rotation(context, clip,
    FVM_SCENE3D_AXIS_X, &value);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)
