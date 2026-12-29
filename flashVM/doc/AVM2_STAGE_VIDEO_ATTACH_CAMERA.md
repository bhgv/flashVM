# StageVideo.attachCamera (SWF17 / FP11.4)

[Русский](AVM2_STAGE_VIDEO_ATTACH_CAMERA.ru.md) · [StageVideo](AVM2_STAGE_VIDEO.md) ·
[Owner C API](FVM_STAGE_VIDEO_ATTACH_CAMERA.md) · [Camera source](AVM1_CAMERA.md)

```actionscript
public function attachCamera(camera:Camera):void
```

Since FlashVM 0.2756, the calling SWF must admit FP11.4 (SWF17 with AUTO
or FP11.4). Older callers cannot read or invoke the method, even with
a plane or bound method obtained from a newer domain. The method is a
fixed nonenumerable trait; `in` and `hasOwnProperty` reflect the same
admission. It cannot be overwritten.

The host first configures a native video plane and authorizes a Camera
using the existing camera API. The guest passes the current Camera
obtained with `Camera.getCamera()`, or null to detach the current source.
The method is synchronous on the context owner and neither opens a device
nor requests permission. It does not grant frame-reading or network access.
All native consumers of a source share the same retained picture.
Reattachment to the same source is a no-op; placement and pan/zoom survive
source changes. Mute clears pictures but keeps the attachment; the owner
revoking or replacing the camera removes all its attachments. The guest
must explicitly attach the newly authorized Camera. Retired plane handles
never rebind even when the host reuses a numerical plane index.

| Failure | Result |
| --- | --- |
| Caller cannot admit FP11.4 | ReferenceError 1069 (missing read/call); writing missing member 1056 |
| Attempt to replace admitted method | ReferenceError 1074 |
| Wrong argument count | ArgumentError 1063 |
| Wrong type | TypeError 1034 |
| Previously authorized but revoked Camera | ArgumentError 2004 |
| Retired plane | IllegalOperationError 2014 |

No source is changed by these failures. A null Camera detaches either
NetStream or Camera. Undefined is coerced to null using the existing
reference conversion. Older `attachNetStream(null)` behavior is preserved.
The owner posts `renderState` (software/unavailable) only at a render
boundary on a change; this is CPU picture readiness, not a hardware claim.

## Example

```actionscript
import flash.media.Camera;
import flash.media.StageVideo;
import flash.events.StageVideoEvent;

if (stage.stageVideos.length != 0) {
    var video:StageVideo = stage.stageVideos[0];
    video.viewPort = new flash.geom.Rectangle(0, 0, 320, 240);
    video.addEventListener(StageVideoEvent.RENDER_STATE, function(e:StageVideoEvent):void {
        trace(e.status);
    });
    var camera:Camera = Camera.getCamera();
    if (camera != null) {
        video.attachCamera(camera);
    }
}
```

The example requires owner authorization and a configured plane. It is
illustrative; [the self-contained ABC regression](../tests/avm2_stage_video_camera.cpp)
runs without ASC or physical devices. It checks both engines, mixed SWF13–17
domains, method capture, exact copied pixels and seven owner render-state
transitions, mute/revoke and stale handles. Device/backend and historical
Adobe acceptance remain separate.

[Versioned dispatcher](../src/avm2/stage_video_attach.cpp) ·
[Owner planes](../src/capi/stage_video_c.cpp) · [Event contract](AVM2_STAGE_VIDEO_EVENTS.md).

Scope acquisition by movie URL — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
<!-- source-links:end -->
