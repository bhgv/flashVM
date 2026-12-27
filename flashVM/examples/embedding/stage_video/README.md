# Native video plane setup (C90)

[Русский](README.ru.md) · [Guide](../../../doc/STAGE_VIDEO_PLANES.md) · [Source](main.c)

A native FlashVM host can declare video planes without opening a window
or requiring an external media library. This example initializes the VM,
opts into two planes, places the first at (10,20) with size 320×180 logical
pixels, consumes its redraw request, reads an empty descriptor and confirms
that copying an absent frame leaves destination storage unchanged. It then
retires the planes and releases the context and runtime.

Build with FVM_BUILD_EXAMPLES=ON and FVM_BUILD_TESTS=ON in a separate
build directory. Both NO_MEDIA and MEDIA are supported for this C90 example.

```sh
cmake --build . --target flashvm_examples_embedding_stage_video_main
./flashvm_examples_embedding_stage_video_main
```

Expected output: PASS C90 native video plane placement and empty snapshot.
It deliberately does not pretend to decode/video-render. For an actual
source and shared snapshots, run the [ScreenVideo test and AVC test](../../../doc/STAGE_VIDEO_PLANES.md#verification).

| API | Use and ownership |
| --- | --- |
| [fvm_stage_video_configure](../../../doc/FVM_STAGE_VIDEO_CONFIGURE.md) | Set host plane count; retirement releases source roots. |
| [fvm_stage_video_count](../../../doc/FVM_STAGE_VIDEO_COUNT.md) | Read context count into local storage. |
| [fvm_stage_video_place](../../../doc/FVM_STAGE_VIDEO_PLACE.md) | Copy geometry; never retains caller's struct. |
| [fvm_stage_video_info](../../../doc/FVM_STAGE_VIDEO_INFO.md) | Copy descriptor after setting struct_size. |
| [fvm_stage_video_copy](../../../doc/FVM_STAGE_VIDEO_COPY.md) | Explicitly returns NOT_FOUND for the empty plane. |
| [fvm_stage_video_attach](../../../doc/FVM_STAGE_VIDEO_ATTACH.md) | Next step for a loaded NetStream; the VM retains it while bound. |

All operations execute synchronously on the owner thread. On failure the
example takes the common cleanup path; no generated media or binaries are committed.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:63](../../../include/flashvm/stage_video.h#L63) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:49](../../../include/flashvm/stage_video.h#L49) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:89](../../../include/flashvm/stage_video.h#L89) |
| `fvm_stage_video_count` | function | [include/flashvm/stage_video.h:54](../../../include/flashvm/stage_video.h#L54) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:78](../../../include/flashvm/stage_video.h#L78) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:70](../../../include/flashvm/stage_video.h#L70) |
<!-- source-links:end -->
