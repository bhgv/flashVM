# SWF 11–12 · StageVideo event payloads and host availability

[Русский](README.ru.md) · [API](../../../doc/AVM2_STAGE_VIDEO_EVENTS.md) · [Source](StageVideoEventsMovie.as)

Build FlashVM with `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle` and optional JIT,
then run from the configured build directory:

```sh
cmake --build . --target flashvm_tests_avm2_stage_video_events
ctest -R '^flashvm_tests_avm2_stage_video_events(_swf10|_swf12)?$' -V
```

ASC compiles the source in both optimization modes. No SWF binary is needed.
The document stops its timeline, prints the public constants, constructs
events with omitted and explicit payloads, and resolves their classes by name.
It registers a renderState listener and sends a synthetic cancelable event;
the handler reads the two strings and calls preventDefault, so dispatchEvent
returns false. Finally, the Stage subscribes to the host availability event.

The C++ harness sets the host plane count, advances the first frame,
prepares the Stage, changes the count and prepares again. With initial
count zero the expected sequence is unavailable, available, unavailable.
It also checks an initially available context, unchanged states, coalescing,
GC, isolated contexts and pre-execution rejection under older versions.
The full [trace](StageVideoEventsMovie.trace.txt) records the zero-count case.
The test destroys its contexts; no plane attachment, media file or device
permission is required. These events do not allocate guest StageVideo objects.

API: [event classes](../../../doc/AVM2_STAGE_VIDEO_EVENTS.md),
[fvm_stage_video_configure](../../../doc/FVM_STAGE_VIDEO_CONFIGURE.md),
[fvm_stage_prepare_render](../../../doc/FVM_STAGE_PREPARE_RENDER.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../../../include/flashvm/stage.h#L118) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../../../include/flashvm/stage_video.h#L68) |
<!-- source-links:end -->
