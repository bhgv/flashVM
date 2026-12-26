# fvm_scene3d_clip_set_transform

[English](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) · [Руководство](SCENE3D_CLIP.ru.md) · [C89 урок](../examples/embedding/scene3d_clip/README.ru.md)

## Назначение

Атомарно переключить нативный клип между пространственной позой и аффинной
матрицей. В отличие от независимого числового API set_pose, установка matrix
одновременно синхронизирует шесть коэффициентов XY с прежним 2D-состоянием:
xx, yx, xy, yy и перенос x/y. Проекция камеры не применяется.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_transform(FVM_Context *context, FVM_Object *clip,
                                        const FVM_Affine *affine,
                                        const FVM_Scene3DMatrix *matrix);
```

[Объявление](../include/flashvm/scene3d.h#L139) · [Реализация](../src/capi/scene3d_clip_binding.cpp#L247)

Библиотека FlashVM, C89, начиная с 0.2509; графический бэкенд не требуется.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст VM, поток-владелец. |
| clip | Удерживаемый нативный клип этого контекста. |
| affine | Необязательная конечная аффинная матрица double в пикселях. При ненулевом указателе matrix должен быть null; применяется affine и удаляется поза. |
| matrix | Необязательная конечная Matrix3D binary32 по столбцам, перенос XYZ в пикселях. При ненулевом указателе affine должен быть null; сохраняется независимая копия и XY. |

Оба null удаляют позу, сохраняя текущую affine. Оба ненулевых указателя недопустимы.

## Результат, ошибки и владение

[`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует новый режим. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — неверные указатели,
чужой клип, нечисловые коэффициенты или два входа сразу. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46)
— отказ создания копии или обновления таблиц. При ошибке прежняя поза и affine
не изменяются. Входы остаются у вызывающего; управляемый снимок принадлежит VM.
Нативный барьер защищает прежний объект при откате. Это синхронный вызов только
из потока-владельца, без callback скрипта, ожидания устройства и запроса вывода.
Хост сам запрашивает обновление кадра, когда это нужно.

## Пример

[Исполняемый урок](../examples/embedding/scene3d_clip/main.c) задаёт X=50, Y=20,
Z=100, проверяет XY-матрицу и затем возвращает исходную affine (10,20).
[Регрессия отказов памяти](../tests/avm2_scene3d_clip.cpp) проходит каждую границу
выделения при первой установке, замене позы и возврате в 2D.

Пока скалярные изменения DisplayObject после установки и проецированная
растеризация не синхронизированы. Не используйте эту XY-аппроксимацию как
перспективную проекцию.

## См. также

[set_pose](FVM_SCENE3D_CLIP_SET_POSE.ru.md) · [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md)


С 0.2511 успешная замена или очистка отвязывает прежнюю живую Matrix3D.
См. [живые привязки](SCENE3D_CLIP.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:139](../include/flashvm/scene3d.h#L139) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
