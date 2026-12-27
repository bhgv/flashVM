# fvm_stage_video_configure

[English](FVM_STAGE_VIDEO_CONFIGURE.md) · [Руководство](STAGE_VIDEO_PLANES.ru.md) · [Урок](../examples/embedding/stage_video/README.ru.md)

```c
#include "flashvm/stage_video.h"
FVM_Result fvm_stage_video_configure(FVM_Context *context, unsigned int count);
```

Задать число видеоплоскостей данного хоста. count от 0 до [FVM_STAGE_VIDEO_MAX_PLANES](../include/flashvm/stage_video.h#L14) (4), начально 0. Это не декларация устройства. Уменьшение отвязывает старшие плоскости, освобождает последние снимки и корни GC. Увеличение сохраняет существующие и создаёт пустые скрытые слоты. [Объекты AS3](AVM2_STAGE_VIDEO.ru.md) удалённых плоскостей сразу теряют доступ и не связываются с заменой по тому же индексу. Прежнее число — без изменений. При изменении запрашивается перерисовка. При следующем выводе владельца может доставляться [StageVideoAvailabilityEvent](AVM2_STAGE_VIDEO_EVENTS.ru.md) для FP10.2 или выше.

context — живой контекст VM. Только поток владельца; вне сбора, освобождения и завершения. Синхронно, без ожидания устройства и вызовов скрипта. Подключить flashvm/stage_video.h и связать с FlashVM.

**Результаты:** [FVM_OK](../include/flashvm/flashvm.h#L44): число принято. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): неверный контекст или число; состояние не меняется.

```c
fvm_stage_video_configure(context, 2);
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
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../include/flashvm/stage_video.h#L68) |
| `FVM_STAGE_VIDEO_MAX_PLANES` | macro / define | [include/flashvm/stage_video.h:14](../include/flashvm/stage_video.h#L14) |
<!-- source-links:end -->
