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

Задать локальный масштаб со знаком. Аргумент конечен и представим в binary32. ScaleZ переводит 2D-клип в 3D даже при 1; X/Y дают [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при отсутствии позы. Другие столбцы и однородная строка не меняются; вырожденный столбец восстанавливается по сохранённому направлению.

При успехе обновляются поза и affine XY, сохраняется идентичность живой Matrix3D и запрашивается перерисовка. При отказе прежние коэффициенты и состояние скаляров сохраняются. При переходе из 2D возможны callback приведения affine до публикации.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | [`FVM_SCENE3D_AXIS_X`](../include/flashvm/scene3d.h#L186), [`FVM_SCENE3D_AXIS_Y`](../include/flashvm/scene3d.h#L187), [`FVM_SCENE3D_AXIS_Z`](../include/flashvm/scene3d.h#L188). |
| value | Масштаб (1 = 100%), конечное binary32. |

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): операция выполнена.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): свойство 2D, использовать прежний affine-путь.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный указатель, ось, владелец, состояние VM или непредставимый результат.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): отказ выделения памяти; состояние прежнее.

## Пример

```c
FVM_Result status = fvm_scene3d_clip_set_scale(context, clip,
    FVM_SCENE3D_AXIS_Z, 2.0);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)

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
| `FVM_SCENE3D_AXIS_X` | enum constant | [include/flashvm/scene3d.h:186](../include/flashvm/scene3d.h#L186) |
| `FVM_SCENE3D_AXIS_Y` | enum constant | [include/flashvm/scene3d.h:187](../include/flashvm/scene3d.h#L187) |
| `FVM_SCENE3D_AXIS_Z` | enum constant | [include/flashvm/scene3d.h:188](../include/flashvm/scene3d.h#L188) |
| `fvm_scene3d_clip_set_scale` | function | [include/flashvm/scene3d.h:233](../include/flashvm/scene3d.h#L233) |
<!-- source-links:end -->
