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

- FVM_OK: запись завершена; для привязанной матрицы запрошен вывод.
- FVM_INVALID_ARGUMENT: null, чужой/неверный объект, фаза GC, неверный владелец или NaN/бесконечные коэффициенты привязки.
- FVM_OUT_OF_MEMORY: отказ оставляет коэффициенты и прежнюю affine неизменными.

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
