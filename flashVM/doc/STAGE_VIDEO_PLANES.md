# Native StageVideo planes (R10)

[Русский](STAGE_VIDEO_PLANES.ru.md) · [C90 tutorial](../examples/embedding/stage_video/README.md) · [NetStream](AVM1_NET_STREAM.md)

A video plane is a separate host presentation target for an existing NetStream or authorized Camera,
not a new decoder and not an ordinary display-list Video. A host may use it
to show video underneath UI, or forward a revisioned picture to a remote
compositor. This checkpoint supplies the common native ownership and timing
path for that work. CPU composition now places the snapshots under the normal display list.
[StageVideo event classes](AVM2_STAGE_VIDEO_EVENTS.md) expose host availability; [AS3 StageVideo handles](AVM2_STAGE_VIDEO.md) bind script to these same planes.

The decoder and playback clock remain the existing NetStream pipeline.
When a frame is actually presented (including the existing cadence, seek and
track selection), an attached source copies RGBA8 once, even if several
planes share it. This prevents a host from accidentally reading a newer
decoded-but-not-presented picture. Initial attachment to a new source starts
from its current cached frame, like Video.attachNetStream. Copies are immutable
until the next publication. No additional codec or OS dependency is required.

The configured count starts at zero. The host can opt into up to four planes.
Each has a rectangle in logical stage pixels and depth; zero extent requests
hiding. Depth increases toward the front, then plane index resolves ties.
A successful movie replacement retires all old streams and placements,
retaining only the host's configured count. A source remains a strong GC
root until its last plane is detached. A closed source remains attached but
has no picture. Ordinary Video targets and source provenance remain unchanged.
There are no new file/network/browser permissions.

Camera attachment shares the source table and memory budget with NetStream.
The host supplies already authorized RGBA frames; a muted camera has no
picture but remains bound. Revocation or replacement removes all its plane
attachments. No permission is acquired and no camera is opened by this API.
See [camera integration](FVM_STAGE_VIDEO_ATTACH_CAMERA.md).

## C API

Include [flashvm/stage_video.h](../include/flashvm/stage_video.h) and link
FlashVM. All calls are synchronous on the owner thread, outside teardown,
collection and resource release. None calls script or a platform renderer.

| Reference | Purpose |
| --- | --- |
| [fvm_stage_video_configure](FVM_STAGE_VIDEO_CONFIGURE.md) | Set host plane count. |
| [fvm_stage_video_count](FVM_STAGE_VIDEO_COUNT.md) | Read count. |
| [fvm_stage_video_attach](FVM_STAGE_VIDEO_ATTACH.md) | Bind or detach a same-context stream. |
| [fvm_stage_video_attach_camera](FVM_STAGE_VIDEO_ATTACH_CAMERA.md) | Bind an authorized camera or detach. |
| [fvm_stage_video_place](FVM_STAGE_VIDEO_PLACE.md) | Set logical destination geometry. |
| [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.md) | Choose AUTO or an explicit clockwise rotation. |
| [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.md) | Read configured and effective rotation. |
| [fvm_stage_video_get_sampling](FVM_STAGE_VIDEO_GET_SAMPLING.md) | Copy source pan/zoom. |
| [fvm_stage_video_set_sampling](FVM_STAGE_VIDEO_SET_SAMPLING.md) | Set source crop independent of placement. |
| [fvm_stage_video_info](FVM_STAGE_VIDEO_INFO.md) | Read a copied descriptor, including frame error and revision. |
| [fvm_stage_video_copy](FVM_STAGE_VIDEO_COPY.md) | Copy exact current-revision pixels to native host storage. |
| [fvm_stage_video_composite](FVM_STAGE_VIDEO_COMPOSITE.md) | Composite on an existing raster before normal Stage display. |

Host read flow: query the descriptor, skip detached/hidden/absent pictures,
allocate a buffer of frame_bytes, then copy using its revision. Pan/zoom affects composition, not the raw source copy; changing sampling advances revision. Check every
result. If the revision is stale, query again. The copy is a trusted host
presentation API, not an AS3 pixel-extraction operation.

The portable bound is 64 MiB retained RGBA for all distinct attached sources
in one context (or a smaller nonzero configured memory limit). A changed
frame size can briefly allocate its replacement before freeing old pixels.
If capture exceeds this limit or allocation fails, the plane reports
[FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) and drops its old frame; unrelated ordinary Video targets
continue. Invalid decoder output reports [FVM_ERROR](../include/flashvm/flashvm.h#L45). Host redraw requests
coalesce through the existing Stage update flag.

## CPU stage composition

The owner clears its raster to the Stage background, calls
[fvm_stage_video_composite](FVM_STAGE_VIDEO_COMPOSITE.md) with the same
viewport matrix, and renders the ordinary display list above the planes.
The shared desktop player follows this order. A configured plane shows its
last presented snapshot with nearest sampling at device pixel centers,
straight-alpha source-over and stable ascending depth/index order.
Translation, resize, rotation, shear and clipping do not change the stored
placement. Missing or failed frames are skipped. The call neither clears
nor allocates destination pixels and never invokes guest code.
Hardware planes and detached recording replay are not implied. The desktop player configures one CPU plane for SWF 11+; embedding contexts select capacity explicitly.

## Verification

Build and run out of tree with tests and examples enabled:

```sh
cmake --build . --target flashvm_tests_stage_video_planes flashvm_tests_stage_video_composite
cmake --build . --target flashvm_examples_embedding_stage_video_main
ctest -R '^(flashvm_tests_stage_video_planes|flashvm_tests_stage_video_composite|flashvm_examples_embedding_stage_video_main)$' -V
```

The regression writes its own ScreenVideo FLV at runtime, exercises actual
owner transport and decoded pixel values without any ordinary Video target,
independent contexts, shared storage, GC, stale revisions, track disable/enable,
close and successful movie replacement. The compositor test checks two deterministic native snapshots, alpha, depth ties,
scaling, shear, rotation, row padding, failure atomicity and ordinary display-list
foreground. The ScreenVideo regression also composites an actually decoded frame.
The [AVC test](FLV_AVC_PLAYBACK.md)
also reads the final actual decoded H.264 image in the AS3 interpreter and JIT
with MEDIA enabled.

Implementation: [state](../src/core/stage_video.hpp),
[presentation boundary](../src/core/stage_video.cpp),
[C API](../src/capi/stage_video_c.cpp),
[GC roots](../src/gc/common/edges.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_stage_video_attach` | function | [include/flashvm/stage_video.h:82](../include/flashvm/stage_video.h#L82) |
| `fvm_stage_video_attach_camera` | function | [include/flashvm/stage_video.h:93](../include/flashvm/stage_video.h#L93) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:173](../include/flashvm/stage_video.h#L173) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../include/flashvm/stage_video.h#L68) |
| `fvm_stage_video_copy` | function | [include/flashvm/stage_video.h:155](../include/flashvm/stage_video.h#L155) |
| `fvm_stage_video_count` | function | [include/flashvm/stage_video.h:73](../include/flashvm/stage_video.h#L73) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_get_sampling` | function | [include/flashvm/stage_video.h:128](../include/flashvm/stage_video.h#L128) |
| `fvm_stage_video_info` | function | [include/flashvm/stage_video.h:144](../include/flashvm/stage_video.h#L144) |
| `fvm_stage_video_place` | function | [include/flashvm/stage_video.h:100](../include/flashvm/stage_video.h#L100) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
| `fvm_stage_video_set_sampling` | function | [include/flashvm/stage_video.h:136](../include/flashvm/stage_video.h#L136) |
<!-- source-links:end -->
