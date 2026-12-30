# fvm_stage_video_get_sampling

[Русский](FVM_STAGE_VIDEO_GET_SAMPLING.ru.md) · [Set sampling](FVM_STAGE_VIDEO_SET_SAMPLING.md) · [Native planes](STAGE_VIDEO_PLANES.md)

Read a plane's source crop even if the plane is detached or hidden.
Include `flashvm/stage_video.h` and link FlashVM.

```c
FVM_Result fvm_stage_video_get_sampling(FVM_Context *context, unsigned int index,
    FVM_StageVideoSampling *out);
```

- `context`: borrowed live VM context, owner thread only, outside
  collection, resource release and destruction.
- `index`: zero-based plane index below configured count.
- `out`: writable nonnull caller-owned structure, filled with four
  independent double values on success: normalized pan_x/pan_y [-1,1],
  zoom_x/zoom_y [1,8]. Defaults are 0,0,1,1.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means the copy was written; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) means invalid
context, index or output and leaves output unchanged. No allocation,
blocking, decoder, redraw, callback, pointer retention, or revision
change. The caller can change its copy without affecting the plane.

```c
FVM_StageVideoSampling copy;
FVM_Result result = fvm_stage_video_get_sampling(context, 0, &copy);
```

Check result before reading the output. [C90 tutorial](../examples/embedding/stage_video/README.md) ·
[Header](../include/flashvm/stage_video.h) · [Implementation](../src/capi/stage_video_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_get_sampling` | function | [include/flashvm/stage_video.h:128](../include/flashvm/stage_video.h#L128) |
| `FVM_StageVideoSampling` | struct | [include/flashvm/stage_video.h:39](../include/flashvm/stage_video.h#L39) |
<!-- source-links:end -->
