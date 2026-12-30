# fvm_stage_video_place

[English](FVM_STAGE_VIDEO_PLACE.md) · [Руководство](STAGE_VIDEO_PLANES.ru.md) · [Урок](../examples/embedding/stage_video/README.ru.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_place(FVM_Context *context, unsigned int index, const FVM_StageVideoPlacement *placement);
```

Скопировать placement для index [0,count). x/y могут быть отрицательными; width/height конечны, неотрицательны. Все четыре координаты — логические пиксели сцены, не twips. Нулевой размер скрывает без отвязки. depth — знаковый порядок рисования; равные значения разрешаются по индексу. Заимствованный placement не удерживается. Изменение увеличивает revision и запрашивает перерисовку; совпадение не меняет.

context — живой контекст VM. Только поток владельца; вне сбора, освобождения и завершения. Синхронно, без ожидания устройства и вызовов скрипта. Подключить flashvm/stage_video.h и связать с FlashVM.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44): положение принято. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный контекст/индекс, null placement, NaN, бесконечность или отрицательный размер; старое положение сохранено.

```c
FVM_StageVideoPlacement p = {10, 20, 320, 180, 0};
fvm_stage_video_place(context, 0, &p);
```

Проверяйте возвращаемый [FVM_Result](../include/flashvm/flashvm.h#L42); полная выполняемая программа показана в уроке. Ссылка на реализацию: [stage_video_c.cpp](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:100](../include/flashvm/stage_video.h#L100) |
| `FVM_StageVideoPlacement` | struct | [include/flashvm/stage_video.h:20](../include/flashvm/stage_video.h#L20) |
<!-- source-links:end -->
