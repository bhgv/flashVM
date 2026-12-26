# fvm_scene3d_clip_set_translation

[English](FVM_SCENE3D_CLIP_SET_TRANSLATION.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_translation(FVM_Context *context, FVM_Object *clip,
                                         unsigned int axis, double value);
```

[Объявление](../include/flashvm/scene3d.h#L215) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L577)

ABI C89, с 0.2512. Общая операция интерпретатора, JIT и C-хоста.

## Назначение

Изменяет одну координату переноса в существующей пространственной позе, сохраняя остальные 15 коэффициентов, объект Matrix3D и его привязку. Запись Z (даже 0) при отсутствии позы переводит текущую локальную affine в 3D. Запись X/Y без позы возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) для прежнего пути 2D.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип этого контекста. |
| axis | [FVM_SCENE3D_AXIS_X](../include/flashvm/scene3d.h#L186), [FVM_SCENE3D_AXIS_Y](../include/flashvm/scene3d.h#L187) или [FVM_SCENE3D_AXIS_Z](../include/flashvm/scene3d.h#L188). |
| value | Конечное число в пикселях в диапазоне binary32 при активной позе или записи Z; округляется к binary32. |

- [FVM_OK](../include/flashvm/flashvm.h#L44): поза обновлена и запрошен вывод без ожидания устройства.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): X/Y и нет локальной пространственной позы; используется прежняя affine-реализация.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный указатель, ось, тип, контекст или фаза жизни; при пространственной записи — неконечное либо непредставимое число.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): внутренний отказ выделения. При отказе публикации прежние поза и affine сохраняются.

При первом переходе чтение affine может вызвать преобразование свойства скриптом. После callback повторно проверяется актуальная поза. Если существует числовая копия без живой обратной связи, запись не создаёт такую связь.

## Пример

```c
FVM_Result status = fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, 125);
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
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:215](../include/flashvm/scene3d.h#L215) |
<!-- source-links:end -->
