# fvm_stage_video_attach

[English](FVM_STAGE_VIDEO_ATTACH.md) · [Руководство](STAGE_VIDEO_PLANES.ru.md) · [Урок](../examples/embedding/stage_video/README.ru.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_attach(FVM_Context *context, unsigned int index, FVM_Object *stream);
```

Связать index из [0,count) с живым объектом NetStream данного контекста либо null для отвязки. Другой тип объекта или чужой контекст недопустим. Источник сильно удерживается, пока его использует хотя бы одна плоскость; пиксели копируются один раз на источник, не на плоскость. Новый источник начинает с кэшированного кадра при наличии. Повтор той же связи или отвязка пустого слота не меняет состояние. При изменении связь сохраняет положение и требует обновления. Владение потоком остаётся у VM.

context — живой контекст VM. Только поток владельца; вне сбора, освобождения и завершения. Синхронно, без ожидания устройства и вызовов скрипта. Подключить flashvm/stage_video.h и связать с FlashVM.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44): связь принята (ошибки выделения/декодера отдельно через frame_status). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный контекст, индекс или поток; состояние сохранено. [FVM_ERROR](../include/flashvm/flashvm.h#L45): нарушение внутреннего инварианта слотов, не ожидается при корректных вызовах.

```c
fvm_stage_video_attach(context, 0, stream);
fvm_stage_video_attach(context, 0, 0);
```

Проверяйте возвращаемый [FVM_Result](../include/flashvm/flashvm.h#L42); полная выполняемая программа показана в уроке. Ссылка на реализацию: [stage_video_c.cpp](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:233](../src/core/runtime.hpp#L233) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:82](../include/flashvm/stage_video.h#L82) |
<!-- source-links:end -->
