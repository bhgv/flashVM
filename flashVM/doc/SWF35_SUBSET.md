# SWF35 and Flash Player 24 (R36)

[Русский](SWF35_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF34](SWF34_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2848 — SWF35 and spherical video metadata

AUTO selects FP24 (2400) for SWF35. The player, C99 Coco/R compiler,
SWL 0.3.48 and Dis IDE selector accept the target. Tests cover 42,282
profile and container combinations, 276 source-built movies in both
engines and 77/54 linker files with and without ZWS.

[MP4 header adapter](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.md) ·
[SDK delta](PLAYERGLOBAL_FP20_30.csv) · [Guest callback](../tests/avm2_stream_mp4.cpp)

The [FP24 release](https://community.adobe.com/questions-638/12-13-2016-release-flash-player-24-712842)
places `sphericalVideoInfo` on the argument passed to `client.onMetaData`.
The SDK has no new NetStream getter for this field. The reader accepts
[Spatial Media v1](https://github.com/google/spatial-media/blob/master/docs/spherical-video-rfc.md).
It does not evaluate the XML. Projection, decoding MP4 samples, v2 metadata
and physical video texture tests remain separate. The 12 guest probes use
SWF34/35 and AUTO, FP23 or FP24 in both engines, with traced strings,
collection before refill and verified native entries when JIT is available.

The SDK comparison also reports TransformGestureEvent and Keyboard changes.
Their exact device semantics and protocol-specific capture consent remain open.
