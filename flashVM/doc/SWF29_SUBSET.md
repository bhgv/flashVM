# SWF29 and Flash Player 18 (R30)

[Русский](SWF29_SUBSET.ru.md) · [Roadmap](SWF13_3D_ROADMAP.md) ·
[SWF28](SWF28_SUBSET.md) · [API profiles](AVM2_API_PROFILE.md)

<a id="targets"></a>
## v0.2840 — SWF29 and raw ATF v3

AUTO selects FP18 (1800) for SWF29. The explicit [FP18 cap](../include/flashvm/avm2_api_profile.h#L38) cannot raise an older movie. SWF30+ stays outside this checkpoint. The native AS3 compiler, Limbo bridge and SWL 0.3.42 accept the exact target. Existing ABC and tag restrictions still apply.

[Texture upload](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) accepts [raw 2D ATF v3](AVM2_STAGE3D_ATF_V2.md) at effective FP18. Legacy and v2 remain available at their own thresholds. The version check and copy share the ByteArray read lock. A malformed or ineligible request cannot start a job or replace old pixels.

[Mixed-domain ABC test](../tests/avm2_stage3d_atf_v2.cpp) submits a DXT base and an independent fourth-slot-only ETC2 replacement. Each decoded pixel is (2,2,255,255) for RGB or (2,2,255,137) for EAC alpha. Both root orders, six profile selections and both engines cover the SWF20/21 and SWF28/29 boundaries, shared source mutation, GC and retained mip tails. [Container tests](../tests/avm2_container_versions.cpp) cover 20,286 plan combinations. The compiler tests play 204 authored files in both modes.

This covers CPU conversion. Versioned cubes, JPEG XR/LZMA and physical compressed resource transfers remain open.
