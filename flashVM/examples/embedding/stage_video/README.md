# Native video plane setup (C90)

[Русский](README.ru.md) · [Guide](../../../doc/STAGE_VIDEO_PLANES.md) · [Source](main.c)

A native FlashVM host can declare video planes without opening a window
or requiring an external media library. This example initializes the VM,
opts into two planes, places the first at (10,20) with size 320×180 logical
pixels, consumes its redraw request, reads an empty descriptor and confirms
that copying an absent frame and compositing an empty plane leave destination
storage unchanged. It then grants a synthetic camera, obtains the existing Camera via the public C API, attaches it, publishes/copies one RGBA pixel, mutes and revokes the source, then
retires the planes and releases the context and runtime.

Build with FVM_BUILD_EXAMPLES=ON and FVM_BUILD_TESTS=ON in a separate
build directory. Both NO_MEDIA and MEDIA are supported for this C90 example.

```sh
cmake --build . --target flashvm_examples_embedding_stage_video_main
./flashvm_examples_embedding_stage_video_main
```

Expected output: PASS C90 native video plane placement, sampling, camera and empty snapshot.
No physical device or decoder is opened. For decoded NetStream sources and shared snapshots, run the [ScreenVideo test and AVC test](../../../doc/STAGE_VIDEO_PLANES.md#verification).

| API | Use and ownership |
| --- | --- |
| [fvm_stage_video_configure](../../../doc/FVM_STAGE_VIDEO_CONFIGURE.md) | Set host plane count; retirement releases source roots. |
| [fvm_stage_video_count](../../../doc/FVM_STAGE_VIDEO_COUNT.md) | Read context count into local storage. |
| [fvm_stage_video_place](../../../doc/FVM_STAGE_VIDEO_PLACE.md) | Copy geometry; never retains caller's struct. |
| [fvm_stage_video_set_sampling](../../../doc/FVM_STAGE_VIDEO_SET_SAMPLING.md) | Copy source crop; never retains caller structure. |
| [fvm_stage_video_get_sampling](../../../doc/FVM_STAGE_VIDEO_GET_SAMPLING.md) | Read independent pan/zoom values into owner storage. |
| [fvm_stage_video_info](../../../doc/FVM_STAGE_VIDEO_INFO.md) | Copy descriptor after setting struct_size. |
| [fvm_stage_video_copy](../../../doc/FVM_STAGE_VIDEO_COPY.md) | Returns NOT_FOUND for the empty plane; copies the camera pixel after publication. |
| [fvm_stage_video_composite](../../../doc/FVM_STAGE_VIDEO_COMPOSITE.md) | Composite the current planes into borrowed pixels; no frame is a no-op. |
| [fvm_stage_video_attach](../../../doc/FVM_STAGE_VIDEO_ATTACH.md) | Next step for a loaded NetStream; the VM retains it while bound. |
| [fvm_stage_video_attach_camera](../../../doc/FVM_STAGE_VIDEO_ATTACH_CAMERA.md) | Bind a host-authorized Camera; no device access. |
| [fvm_avm1_set_camera_source and fvm_avm1_camera_frame](../../../doc/AVM1_CAMERA.md) | Explicit grant, synthetic RGBA picture, mute and revoke. |

All operations execute synchronously on the owner thread. On failure the
example takes the common cleanup path; no generated media or binaries are committed.

The example sets 90° clockwise, reads both angles and restores AUTO before attaching the camera.

[fvm_stage_video_set_rotation](../../../doc/FVM_STAGE_VIDEO_SET_ROTATION.md) · [fvm_stage_video_get_rotation](../../../doc/FVM_STAGE_VIDEO_GET_ROTATION.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_frame` | function | [include/flashvm/avm1_camera.h:43](../../../include/flashvm/avm1_camera.h#L43) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../../../include/flashvm/avm1_camera.h#L34) |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:82](../../../include/flashvm/stage_video.h#L82) |
| `fvm_stage_video_attach_camera` | function | [include/flashvm/stage_video.h:93](../../../include/flashvm/stage_video.h#L93) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:173](../../../include/flashvm/stage_video.h#L173) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../../../include/flashvm/stage_video.h#L68) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:155](../../../include/flashvm/stage_video.h#L155) |
| `fvm_stage_video_count` | function | [include/flashvm/stage_video.h:73](../../../include/flashvm/stage_video.h#L73) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../../../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_get_sampling` | function | [include/flashvm/stage_video.h:128](../../../include/flashvm/stage_video.h#L128) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:144](../../../include/flashvm/stage_video.h#L144) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:100](../../../include/flashvm/stage_video.h#L100) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../../../include/flashvm/stage_video.h#L113) |
| `fvm_stage_video_set_sampling` | function | [include/flashvm/stage_video.h:136](../../../include/flashvm/stage_video.h#L136) |
<!-- source-links:end -->
