# StageVideo event classes (R10)

[Русский](AVM2_STAGE_VIDEO_EVENTS.ru.md) · [Native planes](STAGE_VIDEO_PLANES.md) · [Runnable AS3 example](../examples/actionscript/swf11_stage_video_events/README.md)

These native Event subclasses provide the payload and notification portion of
StageVideo. A configured plane describes a host-managed CPU or platform
presentation destination, not evidence that a GPU decoder, camera, or guest
StageVideo instance exists. The AVM2 API is admitted in FlashVM from FP10.2
(SWF 11–12 with AUTO), using the declaring SWF's API ceiling for class names.

| Class | Constructor and supported fields |
| --- | --- |
| `flash.events.StageVideoAvailabilityEvent` | `(type:String, bubbles:Boolean=false, cancelable:Boolean=false, availability:String=null)`; read-only `availability:String`; `STAGE_VIDEO_AVAILABILITY="stageVideoAvailability"`. |
| `flash.events.StageVideoEvent` | `(type:String, bubbles:Boolean=false, cancelable:Boolean=false, status:String=null, colorSpace:String=null)`; read-only `status:String`, `colorSpace:String`; `RENDER_STATE="renderState"`, `RENDER_STATUS_ACCELERATED="accelerated"`, `RENDER_STATUS_SOFTWARE="software"`, `RENDER_STATUS_UNAVAILABLE="unavailable"`. |
| `flash.media.StageVideoAvailability` | Constants `AVAILABLE="available"`, `UNAVAILABLE="unavailable"`. |

Explicit events use the existing typed EventDispatcher path, including
ordinary cancellation if constructed cancelable. Omitted payload strings
default to null. The shared native event machinery owns the payloads and
handles GC. Color space and status supplied to a synthetic event describe only
that event, not negotiated media capabilities.

## Host availability

A host sets [fvm_stage_video_configure](FVM_STAGE_VIDEO_CONFIGURE.md) to
0–4. This function requests redraw but never calls AS3. During the next owner
[fvm_stage_prepare_render](FVM_STAGE_PREPARE_RENDER.md) for a current Stage
with active root profile FP10.2 or newer, the VM emits a nonbubbling,
noncancelable StageVideoAvailabilityEvent at that Stage. It comes after
fullscreen notification and before `Event.RENDER`. The first boundary
reports the current availability; future boundaries report only a change
between zero and nonzero count. Multiple configuration changes before a
boundary coalesce. A nonzero-to-nonzero change does not emit this event.
An event without registered listeners is not replayed; a new Stage has its
own initial state. Listener failures propagate as usual; once a state is
marked reported it is not replayed on failure. No worker or device callback
invokes a guest listener. The host must prepare the scene before rendering.

## Verification and limits

The [ASC movie and reference trace](../examples/actionscript/swf11_stage_video_events/StageVideoEventsMovie.as)
exercise defaults, constants, reflection, typed dispatch, cancellation and
owner availability in interpreter and JIT. Negative tests reject older
containers/profiles before executing ABC. The tests use native logical
planes, not a physical display or hardware decoder.

[StageVideo handles, Stage.stageVideos and attachNetStream](AVM2_STAGE_VIDEO.md) are now available. Guest attachCamera, automatic renderState delivery, AIR-specific driver/reason/codecInfo and full historical compatibility remain open.
No extra codec or platform dependency is introduced.

Implementation: [native payloads](../src/avm2/payload_events.cpp),
[owner delivery](../src/avm2/stage_video_events.cpp),
[version gate](../src/avm2/builtin_version.hpp),
[host test](../tests/avm2_stage_video_events.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../include/flashvm/stage.h#L118) |
| `fvm_stage_video_configure` | function | [include/flashvm/stage_video.h:50](../include/flashvm/stage_video.h#L50) |
<!-- source-links:end -->
