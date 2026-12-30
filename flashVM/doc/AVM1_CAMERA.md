# Show host camera frames in AVM1

[Русский](AVM1_CAMERA.ru.md) · [AVM1 Video](AVM1_VIDEO.md) · [Multimedia bridge](MULTIMEDIA_BRIDGES.md)

An embedding application can expose one explicitly authorized camera per
FlashVM context. The application opens or stops its capture device and owns
its permissions. The source is visible to movies running in that context.
Choose a context whose movies should share that access.

SWF 11–12 can also show this source in a [StageVideo plane](AVM2_STAGE_VIDEO.md#live-camera). Revocation removes all such bindings.

Install the standard library, then call [`fvm_avm1_set_camera_source`](../include/flashvm/avm1_camera.h#L34) on the
owner thread with a nonempty UTF-8 display name. SWF 6 and later see a single
`Camera.names` entry. `Camera.get()` and `Camera.get(0)` return that camera.
Other indices and a context without a camera return null.

Use an authored Video surface placed under a name such as `preview`.

```actionscript
var camera = Camera.get();
if (camera != null) {
    preview.attachVideo(camera);
    camera.onStatus = function(info) {
        trace(info.code);
    };
}
```

The camera exposes `name`, `index`, `width`, `height`, `fps` and `muted`. Dimensions
describe the last received frame and start at zero. The first frame changes
`muted` to false and delivers `Camera.Unmuted`. Muting clears the attached
pictures and delivers `Camera.Muted` if capture was active. A script can
replace the attachment with a NetStream or detach it with
`preview.attachVideo(null)`.

`camera.setMode(320, 240, 15, true)` requests a new capture mode. Omitted
arguments default to 160 × 120 pixels, 15 frames per second and preference for
frame dimensions. `fps` reports the requested rate. The request belongs to
the existing camera grant and the host applies it between script callbacks.
[Mode request API](FVM_AVM1_CAMERA_TAKE_MODE.md)

`camera.setCursor(visible)` requests cursor visibility in future pictures
from a capture source capable of including a cursor. The host can take
the latest request between callbacks. Linux V4L2 webcam frames keep the
device's own pixels. AS3 `Mouse.hide()` and `Mouse.show()` control the
desktop pointer independently.
[Cursor request API](FVM_AVM1_CAMERA_TAKE_CURSOR.md)

`currentFps` reports delivered frames per second over up to 16 recent frames.
It reads zero before two timed frames are available, while capture is muted,
or after a second without deliveries. A capture mode change, different frame
dimensions or a discontinuity in frame timestamps restarts the measurement.
[Cadence implementation](../src/standard/camera_rate.inc)

## Linux desktop capture

```sh
flashvm_player --list-cameras
flashvm_player --camera /dev/video0 preview.swf
```

The first command lists readable numbered capture devices with streaming
YUYV support. The second grants the named device to the first local SWF context.
Run movies and their loaded code that you trust with this grant. Each root
replacement starts without a camera. The option accepts one local SWF and
uses synchronous playback. Without `--camera`, the player leaves devices
closed. `--mute` controls audio only.

The device must expose single-plane, progressive YUYV capture with V4L2
memory-mapped buffers. The player requests 640 × 480 and uses the dimensions
the driver negotiates within its limits. Frame delivery is nonblocking. If the
device disconnects, the context revokes access and clears attached pictures.
The player negotiates `setMode` with V4L2 on the same descriptor. If the driver
rejects a change, the player restores the earlier capture mode when possible.
Devices with discrete sizes and known frame intervals can prioritize capture
rate when `favorArea` is false. The host forwards V4L2 monotonic capture
timestamps for `currentFps`. Motion detection and camera publishing remain open.

To exercise the real device path with a dedicated test device, set
`FLASHVM_TEST_V4L2_DEVICE=/dev/video0` when running the `flashvm_native_camera`
CTest cases. They check capture cadence in AVM1 and read pixels from `Video`. Set
`FLASHVM_TEST_V4L2_RESIZE=320x180` to also test switching to that native
size during capture, when the test device supports the requested mode.

## Host contract

```c
FVM_Result fvm_avm1_set_camera_source(FVM_Context *context, const char *name);
FVM_Result fvm_avm1_camera_frame(FVM_Context *context, const FVM_MediaFrame *frame);
```

Both functions use a live context on its owner thread between script and
native callbacks. Registration copies `name`. Pass null to revoke access
and clear the previous source. Call again with a new name to replace it.
A revoked Camera reference remains muted. The name limit is
[`FVM_AVM1_CAMERA_NAME_MAX_BYTES`](../include/flashvm/avm1_camera.h#L13).

At each delivery point, supply one [`FVM_MEDIA_VIDEO`](../include/flashvm/multimedia.h#L21) frame in RGBA8 order.
Each row must contain all its pixels, and `size` must cover all declared
rows. The VM copies the pixels before returning and respects a padded
`stride`. A null frame mutes the current source while keeping it available
to `Camera.get()`. If the actual device runs on another thread, transfer a
complete frame to the owner before delivery. Set `has_timestamp` and supply
`seconds` from a consistent monotonic capture clock when available. Otherwise,
delivery times on the owner thread determine the rate. A host using [`fvm_camera_open`](../include/flashvm/multimedia.h#L156)
can pass a decoded frame from [`fvm_media_read`](../include/flashvm/multimedia.h#L161) within that frame's lifetime.

Success returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). Invalid arguments, invalid frame geometry and
entries from inside a callback return [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Publication
without a registered source or registration before standard installation
returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Other failures propagate from allocation, rendering
or the optional `Camera.onStatus` callback.

[Public declarations](../include/flashvm/avm1_camera.h) · [Implementation](../src/standard/camera.cpp) · [Video regression](../tests/swf_video_class.cpp)

Scope acquisition by movie URL — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_frame` | function | [include/flashvm/avm1_camera.h:60](../include/flashvm/avm1_camera.h#L60) |
| `FVM_AVM1_CAMERA_NAME_MAX_BYTES` | macro / define | [include/flashvm/avm1_camera.h:13](../include/flashvm/avm1_camera.h#L13) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `fvm_camera_open` | function | [include/flashvm/multimedia.h:156](../include/flashvm/multimedia.h#L156) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_media_read` | function | [include/flashvm/multimedia.h:161](../include/flashvm/multimedia.h#L161) |
| `FVM_MEDIA_VIDEO` | macro / define | [include/flashvm/multimedia.h:21](../include/flashvm/multimedia.h#L21) |
| `FVM_MediaFrame` | struct | [include/flashvm/multimedia.h:40](../include/flashvm/multimedia.h#L40) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
