# SWF31 and Flash Player 20 (R32)

[Русский](SWF31_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF30](SWF30_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2844 — SWF31, FP20 and StageVideo orientation

AUTO maps SWF31 to FP20 (2000). A lower profile continues to cap each caller.
The C99 Coco/R compiler, SWL 0.3.44, loader and Dis IDE selector share this
range. Tests cover 26,450 combinations of independent plans, 228 compiler
movies in both engines and 65/46 linker files with/without ZWS.

### Orientation

For an effective FP20 stream, FlashVM recognizes an own numeric AMF0
`rotation` on the first indexed FLV `onMetaData` object or ECMA array.
This FlashVM extension interprets ±90, ±180 and ±270 as clockwise degrees.
Absent, nonnumeric, nonfinite and other values yield zero. No getter or
numeric coercion runs. An early preview reads the angle before playback
starts and roots the decoded object until normal delivery, seek or close.
The callback keeps its original timing. The presentation snapshot carries
the angle, allowing [per-plane overrides](FVM_STAGE_VIDEO_SET_ROTATION.md)
and [inspection](FVM_STAGE_VIDEO_GET_ROTATION.md). Pan and zoom operate
in upright coordinates. Raw copies and coded size stay unchanged.

[ScreenVideo](../tests/stage_video_planes.cpp) checks progressive packets,
first preview before callback, GC, shared frames and close. The
[compositor](../tests/stage_video_composite.cpp) checks all pixels of a 3×2
fixture at each angle, clipping, crop, old callers and unchanged timestamps.
See the [C example](../examples/embedding/stage_video/README.md).

The [SDK comparison](PLAYERGLOBAL_FP13_20.csv) shows no FP20 addition for
`drawTrianglesInstanced`. AIR instancing remains separate. MP4 track
matrices, display-list Video orientation, browser acceleration controls,
historical orientation equivalence and cumulative G5 remain open.
