# StageVideo and Stage.stageVideos (R10)

[Русский](AVM2_STAGE_VIDEO.ru.md) · [Event classes](AVM2_STAGE_VIDEO_EVENTS.md) · [Native planes](STAGE_VIDEO_PLANES.md) · [Examples](../examples/actionscript/swf11_stage_video_objects/README.md)

StageVideo is an owner-managed presentation handle over FlashVM's existing
NetStream or host-authorized Camera source and native video plane. It is not a DisplayObject. Its
pixels are composited under the ordinary display list, without requiring an
ordinary Video object. The initial AS3 binding admits `flash.media.StageVideo`,
`Vector.<StageVideo>` and the read-only `Stage.stageVideos` getter from FP10.2
(SWF 11–12 with AUTO). Its EventDispatcher base uses the existing event system. [renderState](AVM2_STAGE_VIDEO_EVENTS.md#owner-renderstate-delivery) reports CPU picture availability before ordinary render.

The host configures a native pool of 0–4 planes independently of decoder
capabilities. The standalone desktop/offscreen player opts into **one CPU
plane** in SWF 11 and above; embedding contexts still start with zero and
select a count via [fvm_stage_video_configure](FVM_STAGE_VIDEO_CONFIGURE.md).
Neither policy claims a hardware decoder. Calling movies outside the
document's sandbox cannot obtain the document's plane list.

## Supported API

| Member | Contract |
| --- | --- |
| `Stage.stageVideos:Vector.<StageVideo>` | Read only. Returns a new initially fixed vector snapshot of the current pool, in ascending plane-index order. Elements are stable handle identities while the plane exists. Changing the returned vector never changes the pool. |
| `StageVideo` | Allocated by Stage only. Explicit construction raises ArgumentError. |
| `StageVideo.viewPort:Rectangle` | Copied logical Stage-pixel destination rectangle. Getter returns a separate Rectangle; setter copies finite coordinates and nonnegative dimensions. Zero extent hides the plane. Invalid geometry raises ArgumentError without changing placement. |
| `StageVideo.depth:int` | Signed ordering among video planes; ascending order, then host index, below normal display objects. |
| `StageVideo.videoWidth:int`, `videoHeight:int` | Read-only dimensions of the currently retained presented source picture, zero if none. |
| `StageVideo.attachNetStream(netStream:NetStream):void` | Retain a same-context stream and present its existing snapshots. Passing null detaches it. No new decoder, network permission, or pixel-access permission. |
| `StageVideo.attachCamera(camera:Camera):void` | [SWF17/FP11.4](AVM2_STAGE_VIDEO_ATTACH_CAMERA.md): bind the current authorized same-context camera; null detaches the source. |
| `StageVideo.pan:Point` | Copied normalized offset on each axis [-1,1], initially (0,0). |
| `StageVideo.zoom:Point` | Copied magnification on each axis [1,8], initially (1,1). |
| `StageVideo.colorSpaces:Vector.<String>` | Read-only, fresh initially fixed empty vector; this CPU RGBA path reports no negotiated color capabilities. |

A plane handle is a managed reference, not a raw pointer or plane number.
The Stage holds each handle in its private managed cache, and the handle
retains its Stage. The GC sees these edges. Reducing the native pool removes
the higher handle edges immediately; re-expanding creates new identities.
A saved retired handle cannot read placement or call attachNetStream/attachCamera on the
new plane at that index (IllegalOperationError). Movie replacement retires
the old handles and detaches their native sources, preserving only host count.
The ordinary Video target and data provenance of the NetStream are unchanged.

```as3
var planes:Vector.<StageVideo> = stage.stageVideos;
if (planes.length != 0) {
    var plane:* = planes[0];
    plane.viewPort = new Rectangle(0, 0, 320, 180);
    plane.depth = 0;
    plane.attachNetStream(stream);
}
```

The example uses a dynamic handle for the property calls because the pinned
independent ASC SDK declares StageVideo but does not declare its full member
list. FlashVM still checks the exact native class, payload type and live
handle; no host stub supplies the implementation.

## Live camera

The owner attaches its current Camera via
[fvm_stage_video_attach_camera](FVM_STAGE_VIDEO_ATTACH_CAMERA.md) after
registering the source through the [camera API](AVM1_CAMERA.md).
Cached and subsequent RGBA frames share the same native snapshot. Mute
clears the picture and dimensions without detaching; revocation/replacement
detaches all consumers of the old source. A new source needs a new binding.
Wrong/revoked objects are rejected by the C API; passing null detaches.
CPU renderState remains software/unavailable.

Since 0.2756 [StageVideo.attachCamera](AVM2_STAGE_VIDEO_ATTACH_CAMERA.md)
is admitted for SWF17/FP11.4 (R23). Admission follows the calling movie,
not the plane's origin. The native owner API remains independent of the
historical profile. The method does not open a physical camera.

## Source sampling

Pan and zoom are independent of viewPort. Magnification selects a fraction
of the source on each axis and pan positions that fraction between the
first and last edge. At unity zoom the entire frame is visible regardless
of pan. Each getter returns a separate Point and each setter copies its
coordinates. NaN, infinity and out-of-range values raise RangeError without
changing the old value; a non-Point value raises TypeError. The source
dimensions are unchanged. Reattachment retains sampling; retirement and
movie replacement reset it. See the [native crop contract](FVM_STAGE_VIDEO_SET_SAMPLING.md)
for the mapping formula. The ranges follow the
[AIR SDK reference](https://airsdk.dev/reference/actionscript/3.0/flash/media/StageVideo.html).
No color space is inferred from a codec identifier.

## Verification and limits

[Source-built example](../examples/actionscript/swf11_stage_video_objects/StageVideoObjectsMovie.as)
checks typed vectors, stable identity, copied viewport, invalid rollback,
read-only dimensions, GC, binding and detaching. The host generates a
compressed original ScreenVideo frame; its decoded red RGBA and composite
placement are verified, without any ordinary Video. Tests shrink, expand
and remove planes, then verify stale read/attach rejection and new identities.
SWF 10 is rejected under older API profiles; SWF 11–12 run with both ASC
optimization settings and VM engines. Synthetic padded camera pictures verify RGBA copying, composition, mute/resume and revocation without a physical device. The desktop source sample checks the
one-plane policy and availability-before-render ordering under SDL dummy.

Still missing: negotiated color metadata, hardware
presentation and full historical/AIR parity. The tests cover the local
logical/CPU path; they do not prove physical-device or all sandbox cases.

Implementation: [StageVideo binding](../src/avm2/stage_video_objects.cpp),
[Stage integration](../src/avm2/stage.cpp), [native host API](../src/capi/stage_video_c.cpp),
[ASC/host runner](../tests/avm2_stage_video_objects.cpp).

StageVideo orientation — [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.md) · [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_video_attach_camera` | function | [include/flashvm/stage_video.h:93](../include/flashvm/stage_video.h#L93) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:68](../include/flashvm/stage_video.h#L68) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
<!-- source-links:end -->
