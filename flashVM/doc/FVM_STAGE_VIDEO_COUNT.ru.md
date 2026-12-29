# fvm_stage_video_count

[English](FVM_STAGE_VIDEO_COUNT.md) · [Руководство](STAGE_VIDEO_PLANES.ru.md) · [Урок](../examples/embedding/stage_video/README.ru.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_count(FVM_Context *context, unsigned int *out);
```

Прочитать объявленное контекстом число плоскостей в память вызывающего out. out обязателен и не сохраняется. До настройки возвращается 0; закрытие потока само число не меняет.

context — живой контекст VM. Только поток владельца; вне сбора, освобождения и завершения. Синхронно, без ожидания устройства и вызовов скрипта. Подключить flashvm/stage_video.h и связать с FlashVM.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44): out записан. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный контекст или null out; out не меняется.

```c
unsigned int count;
fvm_stage_video_count(context, &count);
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
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_count` | function | [include/flashvm/stage_video.h:73](../include/flashvm/stage_video.h#L73) |
<!-- source-links:end -->
