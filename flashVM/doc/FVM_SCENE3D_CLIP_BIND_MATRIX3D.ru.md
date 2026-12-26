# fvm_scene3d_clip_bind_matrix3d

[English](FVM_SCENE3D_CLIP_BIND_MATRIX3D.md) · [Руководство](SCENE3D_CLIP.ru.md)

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_bind_matrix3d(FVM_Context *context, FVM_Object *clip,
                                        FVM_Object *matrix);
```

[Declaration / Объявление](../include/flashvm/scene3d.h#L154) · [Implementation / Реализация](../src/capi/scene3d_clip_binding.cpp#L274)

C89 ABI с FlashVM 0.2511; графический backend не требуется.

## Назначение

Привязать тот же управляемый AVM2 Matrix3D к нативному клипу.
Повторная запись тому же владельцу допустима, второму клипу — нет.
Все коэффициенты должны быть конечными. Синхронизировать непроецированную
XY и запросить перерисовку после успеха. Оба движка AVM2 вызывают этот ABI;
без GPU и callback гостя.

## Параметры и результат

| Параметр | Контракт |
|---|---|
| context | Живой контекст в потоке-владельце. |
| clip | Удерживаемый нативный клип context. |
| matrix | Удерживаемая управляемая Matrix3D context, не числовой буфер. |

- [FVM_OK](../include/flashvm/flashvm.h#L44): привязка опубликована, прежняя другая матрица отвязана.
- [FVM_ERROR](../include/flashvm/flashvm.h#L45): уже привязана к другому клипу (#2189 в AS3).
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный тип/контекст, фаза жизненного цикла либо бесконечные/NaN данные.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): отказ выделения; прежние связи, affine и коэффициенты сохранены.

Взаимные управляемые ссылки обходят оба GC, включая удаление недостижимого
цикла. Не освобождайте объекты вручную. Удерживайте нативные заимствованные
ссылки через pin, если они нужны после сборки. Отвязка через числовые
set_pose/set_transform; присваивание null в AS3 отдельно сбрасывает единичную.

## Пример

```c
/* matrix и clip удерживаются, context жив. */
FVM_Result status = fvm_scene3d_clip_bind_matrix3d(context, clip, matrix);
if (status == FVM_ERROR) {
    /* Использовать другую Matrix3D либо сначала отвязать прежнюю. */
}
```

[Пример AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md) ·
[Тест отказов и GC](../tests/avm2_scene3d_attachment.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_bind_matrix3d` | function | [include/flashvm/scene3d.h:154](../include/flashvm/scene3d.h#L154) |
<!-- source-links:end -->
