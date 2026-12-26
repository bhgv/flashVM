# fvm_scene3d_clip_set_rotation

[English](FVM_SCENE3D_CLIP_SET_ROTATION.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_rotation(FVM_Context *context, FVM_Object *clip,
                                           unsigned int axis, double value);
```

[Объявление](../include/flashvm/scene3d.h#L252) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L609)

C89 ABI с 0.2513. Общий путь для интерпретатора, JIT и хоста C.

## Назначение

Задать конечный угол с нормированием градусов. Поворот использует Rz*Ry*Rx, сохранённые масштабы и направления сдвига осей. X/Y переводят 2D-клип в 3D даже при 0; Z даёт FVM_NOT_FOUND при отсутствии позы. Перенос и однородная строка сохраняются.

При успехе обновляются поза и affine XY, сохраняется идентичность живой Matrix3D и запрашивается перерисовка. При отказе прежние коэффициенты и состояние скаляров сохраняются. При переходе из 2D возможны callback приведения affine до публикации.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | `FVM_SCENE3D_AXIS_X`, `FVM_SCENE3D_AXIS_Y`, `FVM_SCENE3D_AXIS_Z`. |
| value | Конечный угол в градусах. |

- `FVM_OK`: операция выполнена.
- `FVM_NOT_FOUND`: свойство 2D, использовать прежний affine-путь.
- `FVM_INVALID_ARGUMENT`: неверный указатель, ось, владелец, состояние VM или непредставимый результат.
- `FVM_OUT_OF_MEMORY`: отказ выделения памяти; состояние прежнее.

## Пример

```c
FVM_Result status = fvm_scene3d_clip_set_rotation(context, clip,
    FVM_SCENE3D_AXIS_X, 45.0);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)
