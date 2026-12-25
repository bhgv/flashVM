# fvm_scene3d_clip_relative_pose

[English](FVM_SCENE3D_CLIP_RELATIVE_POSE.md) · [Руководство](SCENE3D_CLIP.ru.md) · [C89 урок](../examples/embedding/scene3d_clip/README.ru.md)

## Назначение

Вычислить преобразование координат source в координаты target по двум живым
цепочкам предков. Результат равен обратной мировой матрице target, умноженной
на мировую матрицу source. Включаются смещения scrollRect как в world_pose;
проекция камеры и отсечение не применяются.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_relative_pose(FVM_Context *context, FVM_Object *source,
                                        FVM_Object *target, FVM_Scene3DMatrix *out,
                                        int *source_has_pose);
```

[Объявление](../include/flashvm/scene3d.h#L192) · [Реализация](../src/capi/scene3d_clip.cpp#L203)

Библиотека FlashVM, C89, начиная с 0.2509.

## Параметры

| Параметр | Контракт |
|---|---|
| context | Живой контекст-владелец. |
| source | Удерживаемый нативный исходный клип. |
| target | Удерживаемый нативный целевой клип того же контекста. |
| out | Записываемая матрица binary32 по столбцам, перенос XYZ в пикселях. |
| source_has_pose | Отдельный записываемый int: 1 при явной позе source или его предка, иначе 0. |

## Результат, ошибки и владение

[`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует оба выхода; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает неверный/чужой
клип, вырожденную цель, нечисловые коэффициенты либо циклическую или слишком
длинную цепочку. Возможно распространение [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) и ошибок
скриптового преобразования affine. При отказе выходы сохраняются.
Вызов синхронный в потоке-владельце, не ждёт GPU. Выходы принадлежат вызывающему,
не пересекаются; обе цепочки удерживаются барьером GC. Чтение affine может
вызвать скрипт, поэтому это не зафиксированный снимок графа. Сторонние эффекты
callback не откатываются.

## Пример и ограничения

[Урок C89](../examples/embedding/scene3d_clip/main.c) возвращает для потомка
относительно родителя перенос (5,7,0), хотя родитель находится на Z=100.
Цель может быть 2D, обе матрицы имеют общее математическое мировое пространство.
Политика разных Stage/Loader, пиксельная проекция и точный эталон Player пока
не приняты. Для флага 0 C API всё равно возвращает матрицу; AS3-адаптер
возвращает null при отсутствии пространственных предков.

## См. также

[world_pose](FVM_SCENE3D_CLIP_WORLD_POSE.ru.md) · [Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.ru.md)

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
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:192](../include/flashvm/scene3d.h#L192) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
