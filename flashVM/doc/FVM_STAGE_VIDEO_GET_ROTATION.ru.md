# fvm_stage_video_get_rotation

[English](FVM_STAGE_VIDEO_GET_ROTATION.md) · [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.ru.md) · [StageVideo](STAGE_VIDEO_PLANES.ru.md) · [SWF31](SWF31_SUBSET.ru.md#targets)

```c
FVM_Result fvm_stage_video_get_rotation(FVM_Context *context, unsigned int index, int *configured, int *effective);
```

Подключите FlashVM и заголовок `flashvm/stage_video.h`. Вызов выполняется
в потоке владельца живого заимствованного контекста вне GC, освобождения
ресурсов и уничтожения. Индекс активной плоскости `index` от нуля до
количества минус один. Без выделения памяти, ожидания, ввода-вывода,
вызова скрипта и создания декодера. Доступно хостам с CPU-композицией
независимо от версии гостя. Ошибка аргументов возвращает
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) с сохранением состояния и выходов.

Передайте два разных ненулевых адреса вызывающего. При [`FVM_OK`](../include/flashvm/flashvm.h#L44) в
`configured` записывается настройка или [`FVM_STAGE_VIDEO_ROTATION_AUTO`](../include/flashvm/stage_video.h#L106)
(-1), а в `effective` угол 0, 90, 180 или 270 по часовой стрелке.
В AUTO без ориентированного кадра угол нулевой. Адреса не сохраняются.
Чтение не запрашивает перерисовку и сохраняет ревизию.

```c
#include "flashvm/stage_video.h"

FVM_Result rotate_plane(FVM_Context *context)
{
    int configured;
    int effective;
    FVM_Result result = fvm_stage_video_set_rotation(context, 0, 90);
    if (result != FVM_OK)
    {
        return result;
    }
    return fvm_stage_video_get_rotation(context, 0, &configured, &effective);
}
```

[main.c](../examples/embedding/stage_video/main.c) · [README](../examples/embedding/stage_video/README.ru.md)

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
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `FVM_STAGE_VIDEO_ROTATION_AUTO` | macro / define | [include/flashvm/stage_video.h:106](../include/flashvm/stage_video.h#L106) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
<!-- source-links:end -->
