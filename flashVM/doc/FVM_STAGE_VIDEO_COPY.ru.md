# fvm_stage_video_copy

[English](FVM_STAGE_VIDEO_COPY.md) · [Руководство](STAGE_VIDEO_PLANES.ru.md) · [Урок](../examples/embedding/stage_video/README.ru.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_copy(FVM_Context *context, unsigned int index, unsigned long revision, void *dst, size_t capacity);
```

Копировать текущий кадр index [0,count) только для точного ранее прочитанного revision. dst — память вызывающего для записи не менее capacity байтов, не удерживается. Требуемый объём frame_bytes. Плотные строки RGBA8 с прямой альфой, сверху слева, без padding. Больший буфер допускается; записывается только frame_bytes. Это вывод доверенному нативному хосту, не чтение пикселей из AS3. Без исполнения скрипта или декодирования.

context — живой контекст VM. Только поток владельца; вне сбора, освобождения и завершения. Синхронно, без ожидания устройства и вызовов скрипта. Подключить flashvm/stage_video.h и связать с FlashVM.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44): кадр скопирован. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): просроченный/нулевой revision, нет связи или кадра. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный контекст/индекс, null или короткий буфер. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) или [FVM_ERROR](../include/flashvm/flashvm.h#L45): ошибка текущего снимка. При любом отказе память назначения сохранена.

```c
fvm_stage_video_copy(context, 0, info.revision, pixels, info.frame_bytes);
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
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:155](../include/flashvm/stage_video.h#L155) |
<!-- source-links:end -->
