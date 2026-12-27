# SWF 11–12 · StageVideo objects, NetStream and Camera


**Historical profile:** Camera is attached by the native owner C API; guest attachCamera is unavailable until FP11.4 (R23).
[Русский](README.ru.md) · [API](../../../doc/AVM2_STAGE_VIDEO.md) · [Source](StageVideoObjectsMovie.as)

Configure FlashVM out of tree with `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`.
Build and run:

```sh
cmake --build . --target flashvm_tests_avm2_stage_video_objects
ctest -R '^flashvm_tests_avm2_stage_video_objects(_swf10|_swf12)?$' -V
```

The owner initially configures two planes. The movie obtains a typed vector,
retains the two identities, copies a Rectangle into viewPort and modifies
the original Rectangle and the getter's copy to prove independence. A
negative extent and a write to videoWidth are rejected. The movie also checks default pan/zoom, copied Points, independent axes, range/NaN/type rejection and an independent empty colorSpaces vector. The movie binds a
local NetStream to the first plane and asks for clip.flv; the runner supplies
an original compressed red ScreenVideo frame, checks native source dimensions,
pixel data and CPU composition at the destination (3,4). The remaining
render callbacks compare the guest snapshots with the host's pool after
count changes 2→1→2→0→1. They detach the source and reject old handles
before and after recreation. A StageVideoEvent listener verifies initial unavailable, software after the frame, detach and reattach; repeated states produce no event. Delivery never enters script directly from decode. The event target, nonbubbling/noncancelable flags and null colorSpace are checked. The [trace](StageVideoObjectsMovie.trace.txt)
is checked exactly, in interpreter and JIT, including both ASC modes.

For the desktop player's one-plane policy, build `flashvm_player` too and
run `ctest -R '^flashvm_stage_video_desktop_host$' -V`. The
[desktop source](StageVideoPlayerMovie.as) tests the default CPU plane,
viewport and the order of availability and render using SDL dummy.
After pool recreation the host provides a synthetic padded camera picture. The guest checks typed attachment, mute/resume and revocation; the runner verifies exact RGBA and destination corners. No physical camera, display, GPU or media file is required.

API: [StageVideo](../../../doc/AVM2_STAGE_VIDEO.md),
[events](../../../doc/AVM2_STAGE_VIDEO_EVENTS.md),
[native planes](../../../doc/STAGE_VIDEO_PLANES.md).
