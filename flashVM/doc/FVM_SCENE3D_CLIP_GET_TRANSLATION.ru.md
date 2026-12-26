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

Читает координату локального переноса в пикселях из заданной пространственной позы. При отсутствии позы чтение Z возвращает 0 без перехода в 3D, чтение X/Y возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) для прежнего пути 2D.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | [FVM_SCENE3D_AXIS_X](../include/flashvm/scene3d.h#L186), [FVM_SCENE3D_AXIS_Y](../include/flashvm/scene3d.h#L187) или [FVM_SCENE3D_AXIS_Z](../include/flashvm/scene3d.h#L188). |
| out | Указатель на доступный для записи double. При ошибке значение сохраняется. |

- [FVM_OK](../include/flashvm/flashvm.h#L44): результат записан в out.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): X/Y и нет локальной пространственной позы; используется прежняя affine-реализация.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный указатель, ось, тип, контекст или фаза жизни.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): отказ выделения памяти при внутреннем поиске; out не изменяется.

Чтение не создаёт живую привязку, не запрашивает вывод и не проецирует точку.

## Пример

```c
double z;
FVM_Result status = fvm_scene3d_clip_get_translation(context, clip, FVM_SCENE3D_AXIS_Z, &z);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[Свойства AS3](AVM2_DISPLAYOBJECT_Z.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)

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
| `fvm_scene3d_clip_get_translation` | function | [include/flashvm/scene3d.h:199](../include/flashvm/scene3d.h#L199) |
<!-- source-links:end -->
