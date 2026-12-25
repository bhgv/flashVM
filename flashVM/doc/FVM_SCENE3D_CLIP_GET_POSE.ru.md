# fvm_scene3d_clip_get_pose

[English](FVM_SCENE3D_CLIP_GET_POSE.md) · [Руководство](SCENE3D_CLIP.ru.md) · [Урок C89](../examples/embedding/scene3d_clip/README.ru.md)

## Чтение независимой копии заданной позы

Копирует явно сохранённую матрицу клипа в память вызывающего. Возвращает только заданную матрицу, без предков и scrollRect. Для учёта этих преобразований и affine используйте мировой запрос.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_pose(FVM_Context *context, FVM_Object *clip,
                                           FVM_Scene3DMatrix *out);
```

[Объявление](../include/flashvm/scene3d.h#L107) · [Реализация](../src/capi/scene3d_clip.cpp#L116)

Библиотека FlashVM, начиная с 0.2508, ABI C89; специальный графический бэкенд не нужен.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой ненулевой [`FVM_Context`](../src/core/runtime.hpp#L373) потока-владельца. |
| clip | Живой удерживаемый нативный клип того же контекста. |
| out | Доступная для записи [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21). При успехе получает все 16 коэффициентов binary32 без указателей на управляемые данные. |

## Результат и ошибки

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает запись копии. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) — нет явной позы, out прежний. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверный/чужой клип, нулевой аргумент или повреждённая приватная запись. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) возможен при отказе внутреннего выделения во время поиска. При любом отказе out неизменен.

## Владение, потоки и время жизни

Вызывающий удерживает живой clip на время вызова и пока использует указатель. Эти функции не допускают вызовы из чужого потока. Нативный барьер защищает управляемые объекты внутри вызова. Нет возвращаемого объекта, callback VM или ожидания устройства. Скопированные коэффициенты пригодны после уничтожения контекста. Изменение out не меняет клип.

## Пример и ограничения

Урок читает позу для проверки глубины 100 и проверяет [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) после удаления.

Независимый числовой API не меняет affine прежнего вывода или ввод. Начиная с 0.2509, [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) читает эту позу, а [set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) синхронизирует XY. Полное поведение Stage и сериализация позы остаются открытыми.

## См. также

[set_pose](FVM_SCENE3D_CLIP_SET_POSE.ru.md) · [world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.ru.md)


С 0.2511 числовое чтение остаётся независимой копией, даже если объект живой.
См. [живые привязки](SCENE3D_CLIP.ru.md).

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
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:107](../include/flashvm/scene3d.h#L107) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
