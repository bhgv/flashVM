# fvm_scene3d_clip_set_scale

[English](FVM_SCENE3D_CLIP_SET_SCALE.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_scale(FVM_Context *context, FVM_Object *clip,
                                           unsigned int axis, double value);
```

[Объявление](../include/flashvm/scene3d.h#L233) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L593)

C89 ABI с 0.2513. Общий путь для интерпретатора, JIT и хоста C.

## Назначение

Задать локальный масштаб со знаком. Аргумент конечен и представим в binary32. ScaleZ переводит 2D-клип в 3D даже при 1; X/Y дают FVM_NOT_FOUND при отсутствии позы. Другие столбцы и однородная строка не меняются; вырожденный столбец восстанавливается по сохранённому направлению.

При успехе обновляются поза и affine XY, сохраняется идентичность живой Matrix3D и запрашивается перерисовка. При отказе прежние коэффициенты и состояние скаляров сохраняются. При переходе из 2D возможны callback приведения affine до публикации.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | `FVM_SCENE3D_AXIS_X`, `FVM_SCENE3D_AXIS_Y`, `FVM_SCENE3D_AXIS_Z`. |
| value | Масштаб (1 = 100%), конечное binary32. |

- `FVM_OK`: операция выполнена.
- `FVM_NOT_FOUND`: свойство 2D, использовать прежний affine-путь.
- `FVM_INVALID_ARGUMENT`: неверный указатель, ось, владелец, состояние VM или непредставимый результат.
- `FVM_OUT_OF_MEMORY`: отказ выделения памяти; состояние прежнее.

## Пример

```c
FVM_Result status = fvm_scene3d_clip_set_scale(context, clip,
    FVM_SCENE3D_AXIS_Z, 2.0);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)
