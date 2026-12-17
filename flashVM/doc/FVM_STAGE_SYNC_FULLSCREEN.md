# Sample the fullscreen presentation

[Русский](FVM_STAGE_SYNC_FULLSCREEN.ru.md) · [Window adapter](FVM_STAGE_SET_FULLSCREEN_HOST.md)

[`fvm_stage_sync_fullscreen`](../include/flashvm/stage_fullscreen.h#L64) in [flashvm/stage_fullscreen.h](../include/flashvm/stage_fullscreen.h)
samples a bound native window and copies the result to the supplied
`FVM_StageFullscreenView *view`. Call it with the loaded `context` on
the window owner between script invocations. It calls the adapter
synchronously. The VM retains no output pointer.

`active` reports fullscreen. If `cropped` is set, `x`, `y`, `width`
and `height` describe the source rectangle in Stage coordinates. Draw
that part of Stage and apply the inverse presentation transform to
pointer events. With no active binding or an AVM1 movie, all output
fields are zero. If the adapter cannot query the display, the last
confirmed mode and crop are used.

The function returns [`FVM_OK`](../include/flashvm/flashvm.h#L44), [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid
arguments, unsafe call timing or malformed callback data, or
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) if allocation fails. Other query failures are
returned to the caller. A changed native mode schedules an update.
[`fvm_stage_prepare_render`](../include/flashvm/stage.h#L111) delivers the pending FullScreenEvent before
render listeners, using the last confirmed state.

```c
result = fvm_stage_sync_fullscreen(context, &placement);
if (result == FVM_OK)
{
    result = fvm_stage_prepare_render(context);
}
```

The query observes exits initiated by the window. After a successful
prepare, use the copied placement to configure the raster and input.
See the [SDL projection and viewport](../frontend/common/sdl_window_stage.inc).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:111](../include/flashvm/stage.h#L111) |
| `fvm_stage_sync_fullscreen` | function | [include/flashvm/stage_fullscreen.h:64](../include/flashvm/stage_fullscreen.h#L64) |
| `FVM_StageFullscreenView` | struct | [include/flashvm/stage_fullscreen.h:30](../include/flashvm/stage_fullscreen.h#L30) |
<!-- source-links:end -->
