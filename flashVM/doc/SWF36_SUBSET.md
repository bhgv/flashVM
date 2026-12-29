# SWF36 and Flash Player 25 (R37)

[Русский](SWF36_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF35](SWF35_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2850 — SWF36 and capture by movie URL

AUTO selects FP25 (2500) for SWF36. The player, C99 Coco/R compiler,
SWL 0.3.49 and Dis IDE selector accept the target. Checks cover 47,040
profile and container combinations, 288 source-built movies in both
engines and 80/56 linker files with and without ZWS.

[Scoped capture](AVM2_CAPTURE_GRANTS.md) · [SDK comparison](PLAYERGLOBAL_FP20_30.csv)

The [FP24 release](https://community.adobe.com/questions-638/12-13-2016-release-flash-player-24-712842)
already separates HTTP and HTTPS consent. R37 exercises that boundary under
both SWF35 and SWF36. The supplied FP25 SDK delta contains no new flash.*
member. The host can apply the stricter URL rule at any API level.

The [guest test](../tests/avm2_capture_origin.cpp) uses 12 HTTP/HTTPS pairs,
including a lower API cap. It checks access before and after the grant,
a port change, failed replacement, GC, exchange of source permissions,
active microphone monitor shutdown and stale StageVideo revisions. The
Linux build uses synthetic RGBA and PCM. Physical V4L2, ALSA and system
consent dialogs still need a host with those devices.
