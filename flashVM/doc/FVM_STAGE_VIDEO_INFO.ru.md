# fvm_stage_video_info

[English](FVM_STAGE_VIDEO_INFO.md) · [Руководство](STAGE_VIDEO_PLANES.ru.md) · [Урок](../examples/embedding/stage_video/README.ru.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_info(FVM_Context *context, unsigned int index, FVM_StageVideoInfo *out);
```

Прочитать index [0,count) в память вызывающего out, заранее установить out->struct_size = sizeof(*out). revision ненулевой, локален контексту; placement — копия. attached = 1 при привязанном NetStream или Camera. frame_status: [FVM_OK](../include/flashvm/flashvm.h#L44) — кадр есть, [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — отсутствует, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — отказ бюджета/выделения, [FVM_ERROR](../include/flashvm/flashvm.h#L45) — неверный вывод декодера. video_width/video_height — пиксели источника, frame_bytes — точный объём плотного RGBA8; без кадра всё ноль. Нет указателей VM или передачи владения кадром.

context — живой контекст VM. Только поток владельца; вне сбора, освобождения и завершения. Синхронно, без ожидания устройства и вызовов скрипта. Подключить flashvm/stage_video.h и связать с FlashVM.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44): описатель записан, кадр может отсутствовать. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный контекст/индекс, буфер или размер структуры; out сохранён.

```c
FVM_StageVideoInfo info;
info.struct_size = sizeof(info);
fvm_stage_video_info(context, 0, &info);
```

Проверяйте возвращаемый [FVM_Result](../include/flashvm/flashvm.h#L42); полная выполняемая программа показана в уроке. Ссылка на реализацию: [stage_video_c.cpp](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:124](../include/flashvm/stage_video.h#L124) |
| `FVM_StageVideoInfo` | struct | [include/flashvm/stage_video.h:49](../include/flashvm/stage_video.h#L49) |
<!-- source-links:end -->
