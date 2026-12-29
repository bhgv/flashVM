# fvm_scene3d_clip_get_scale

[English](FVM_SCENE3D_CLIP_GET_SCALE.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_scale(FVM_Context *context, FVM_Object *clip,
                                           unsigned int axis, double *out);
```

[Объявление](../include/flashvm/scene3d.h#L223) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L585)

C89 ABI с 0.2513. Общий путь для интерпретатора, JIT и хоста C.

## Назначение

Прочитать локальный масштаб со знаком. 1 означает 100%. Для 2D-клипа Z равен 1 без перехода в 3D; X/Y дают [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) для прежнего affine-пути.

Чтение не создаёт живую привязку, не запрашивает перерисовку и не вызывает гостевой код.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | [`FVM_SCENE3D_AXIS_X`](../include/flashvm/scene3d.h#L229), [`FVM_SCENE3D_AXIS_Y`](../include/flashvm/scene3d.h#L230), [`FVM_SCENE3D_AXIS_Z`](../include/flashvm/scene3d.h#L231). |
| out | Доступный для записи double, при ошибке не меняется. |

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): операция выполнена.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): свойство 2D, использовать прежний affine-путь.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный указатель, ось, владелец, состояние VM.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): отказ выделения памяти; состояние прежнее.

## Пример

```c
double value;
FVM_Result status = fvm_scene3d_clip_get_scale(context, clip,
    FVM_SCENE3D_AXIS_Z, &value);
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
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SCENE3D_AXIS_X` | enum constant | [include/flashvm/scene3d.h:229](../include/flashvm/scene3d.h#L229) |
| `FVM_SCENE3D_AXIS_Y` | enum constant | [include/flashvm/scene3d.h:230](../include/flashvm/scene3d.h#L230) |
| `FVM_SCENE3D_AXIS_Z` | enum constant | [include/flashvm/scene3d.h:231](../include/flashvm/scene3d.h#L231) |
| `fvm_scene3d_clip_get_scale` | function | [include/flashvm/scene3d.h:266](../include/flashvm/scene3d.h#L266) |
<!-- source-links:end -->
