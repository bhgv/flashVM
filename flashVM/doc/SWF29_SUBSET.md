# SWF29 and Flash Player 18 (R30)

[Русский](SWF29_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF28](SWF28_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2840 — SWF29 and raw ATF v3

AUTO selects FP18 (1800) for SWF29. The explicit [FP18 cap](../include/flashvm/avm2_api_profile.h#L38) cannot raise an older movie. SWF30+ stays outside this checkpoint. The native AS3 compiler, Limbo bridge and SWL 0.3.42 accept the exact target. Existing ABC and tag restrictions still apply.

[Texture upload](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) accepts [raw 2D ATF v3](AVM2_STAGE3D_ATF_V2.md) at effective FP18. Legacy and v2 remain available at their own thresholds. The version check and copy share the ByteArray read lock. A malformed or ineligible request cannot start a job or replace old pixels.

[Mixed-domain ABC test](../tests/avm2_stage3d_atf_v2.cpp) submits a DXT base and an independent fourth-slot-only ETC2 replacement. Each decoded pixel is (2,2,255,255) for RGB or (2,2,255,137) for EAC alpha. Both root orders, six profile selections and both engines cover the SWF20/21 and SWF28/29 boundaries, shared source mutation, GC and retained mip tails. [Container tests](../tests/avm2_container_versions.cpp) cover 20,286 plan combinations. The compiler tests play 204 authored files in both modes.

This covers CPU conversion. Versioned cubes, JPEG XR/LZMA and physical compressed resource transfers remain open.

<a id="scale"></a>
## v0.2841 — Stage3D pixel density and browser zoom

[Host scale](FVM_STAGE_SET_DISPLAY_SCALE.md) separates display density, browser zoom and logical window dimensions. [Context3D.configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) uses the caller’s effective API. [SDL](../frontend/common/sdl_window_stage.inc) reports renderer density on its longer window axis and browser zoom 1. Embedders should supply their measured values. [Composition](../src/capi/stage_video_composite.cpp) samples the full physical front into the requested logical rectangle before the existing host transform. A denser layer cannot enlarge the logical Stage.

The [guest fixture](../tests/avm2_stage3d_zoom.cpp) covers 684 combinations of SWF16 with SWF17–43 in both root orders and with AIR SWF44/50/51 as root, six API ceilings and both engines. It checks reflection, sealed reads, write rejection, non-integral scaling, event order, reentry, context replacement, rollback on second-plane memory and extent errors, padded placement and output pixels. Targeted ASan/UBSan and SDL dummy tests passed on Linux x64. No physical HiDPI monitor, browser plug-in or mobile GPU was used. See [per-axis limits](AVM2_CONTEXT3D_BUFFER_LIMITS.md) for the FP15 scaling rules. Physical driver validation remains open.
