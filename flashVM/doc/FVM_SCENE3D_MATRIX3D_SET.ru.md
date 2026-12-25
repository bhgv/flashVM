# fvm_scene3d_matrix3d_set

[English](FVM_SCENE3D_MATRIX3D_SET.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_matrix3d_set(FVM_Context *context, FVM_Object *matrix,
                                   const FVM_Scene3DMatrix *values);
```

[Declaration / Объявление](../include/flashvm/scene3d.h#L178) · [Implementation / Реализация](../src/capi/scene3d_clip_binding.cpp#L324)

C89 ABI с FlashVM 0.2511; графический backend не требуется.

## Назначение

Скопировать все 16 коэффициентов binary32 по столбцам в управляемую Matrix3D.
Отдельный объект допускает произвольные коэффициенты, в том числе NaN и
бесконечность. Привязанный объект допускает только конечные числа, при
успехе affine XY публикуется до коэффициентов. Это общий барьер записи обоих
движков AVM2 для rawData, position и методов изменения матриц.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст, поток-владелец. |
| matrix | Удерживаемая Matrix3D context. |
| values | Доступный для чтения буфер 16 коэффициентов; XYZ переноса в пикселях. |

- [FVM_OK](../include/flashvm/flashvm.h#L44): запись завершена; для привязанной матрицы запрошен вывод.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): null, чужой/неверный объект, фаза GC, неверный владелец или NaN/бесконечные коэффициенты привязки.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): отказ оставляет коэффициенты и прежнюю affine неизменными.

Без callback гостя и ожидания устройства. Буфер остаётся у вызывающего;
Matrix3D и её владелец обслуживаются GC. Affine XY не является проекцией.
Обратная синхронизация скалярных свойств с матрицей пока открыта.

## Пример

```c
FVM_Scene3DMatrix pose;
if (fvm_scene3d_clip_get_pose(context, clip, &pose) == FVM_OK) {
    pose.values[12] += 10.0f;
    /* matrix — удерживаемая живая Matrix3D clip. */
    fvm_scene3d_matrix3d_set(context, matrix, &pose);
}
```

[Живая привязка](FVM_SCENE3D_CLIP_BIND_MATRIX3D.ru.md) ·
[Тест отказов и GC](../tests/avm2_scene3d_attachment.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:107](../include/flashvm/scene3d.h#L107) |
| `fvm_scene3d_matrix3d_set` | function | [include/flashvm/scene3d.h:178](../include/flashvm/scene3d.h#L178) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
