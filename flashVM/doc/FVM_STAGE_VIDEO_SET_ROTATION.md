# fvm_stage_video_set_rotation

[Русский](FVM_STAGE_VIDEO_SET_ROTATION.ru.md) · [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.md) · [StageVideo](STAGE_VIDEO_PLANES.md) · [SWF31](SWF31_SUBSET.md#targets)

```c
FVM_Result fvm_stage_video_set_rotation(FVM_Context *context, unsigned int index, int degrees);
```

Link FlashVM and include `flashvm/stage_video.h`. Call on the owner thread
of the borrowed live context, outside collection, resource release and
destruction. `index` selects an active plane from zero to count minus one.
No allocation, blocking, I/O, guest call or new decoder. Available to CPU
hosts independently of guest version. Invalid arguments return
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) without changing state or outputs.

`degrees` accepts 0, 90, 180 or 270 clockwise before pan and zoom.
The default [`FVM_STAGE_VIDEO_ROTATION_AUTO`](../include/flashvm/stage_video.h#L106) (-1) follows each snapshot.
Explicit zero suppresses metadata. The setting survives source changes
and resets on plane retirement or movie replacement. [`FVM_OK`](../include/flashvm/flashvm.h#L44) means
accepted. A change requests redraw and advances the revision once.
The original RGBA rows and coded dimensions remain intact.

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

[main.c](../examples/embedding/stage_video/main.c) · [README](../examples/embedding/stage_video/README.md)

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
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `FVM_STAGE_VIDEO_ROTATION_AUTO` | macro / define | [include/flashvm/stage_video.h:106](../include/flashvm/stage_video.h#L106) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
<!-- source-links:end -->
