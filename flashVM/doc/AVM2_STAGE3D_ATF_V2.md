# Stage3D versioned ATF v2 / v3 (SWF21 / SWF29)

[Русский](AVM2_STAGE3D_ATF_V2.ru.md) · [Upload API](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) ·
[Native ATF](GRAPHICS_ATF.md) · [Mip residency](AVM2_STAGE3D_STREAMING.md) · [Roadmap](SWF13_3D_ROADMAP.md)

Version 0.2773 extends the existing guest
`Texture.uploadCompressedTextureFromByteArray(data, byteArrayOffset, async)`
without a new entry point or ABI change. The
[AIR SDK ActionScript API reference](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/textures/Texture.html)
requires SWF21 for ATF v2 and SWF29 for ATF v3.

| Guest caller | Legacy raw ATF | Versioned 2D raw ATF v2 | ATF v3 |
| --- | --- | --- | --- |
| SWF13–16 / FP11.0–11.3 | COMPRESSED | Rejected | Rejected |
| SWF17–20 / FP11.4–11.7 | COMPRESSED and COMPRESSED_ALPHA | Rejected | Rejected |
| SWF21–28 / FP11.8–17 | Both formats | Both formats | Rejected |
| [SWF29 / FP18](SWF29_SUBSET.md#targets) | Both formats | Both formats | Both formats since 0.2840 |

The effective profile of the invoking movie, not the Stage owner or texture
origin, determines admission. Explicitly selecting FP11.7 for SWF21+ still
rejects v2. Both the 2D texture's encoding and all dimensions must match.
Legacy cubes remain supported; versioned cubes remain excluded.

## Framing, publication and limits

The adapter checks the extended marker/version under the same scoped
ByteArray read access used for probing and copying the exact encoded span,
including shared backing. The native parser validates BE32 lengths,
reserved bytes, power-of-two dimensions 1..2048, at most 12 levels,
and a complete DXT1/DXT5, ETC1 (including dual alpha), PVRTC1 or v3 ETC2/EAC representation.
An explicit mip prefix is allowed only with an all-zero omitted tail.
Guest upload starts at base mip zero; existing finer/coarser untouched
destination mips are retained. The format and guest profile must agree.

No new memory limits: the input/decoded/publication charge, per-device
budgets, per-texture outstanding upload restriction and owner/lifetime
contract are those of the existing upload API. ByteArray position and endian
are not modified. Sync publishes before returning; async captures a stable
snapshot, publishes on the owner boundary, and reports the existing success
or failure event. No guest-visible publication from the decoder thread.
Malformed and excluded versions fail before enqueueing; failed publication
preserves the previous pixels. Streamed textures mark only the published
range, never the omitted tail.

This is CPU RGBA8 decoding and logical mip residency. No physical compressed
GPU allocation/transfer, JPEG XR/LZMA, versioned cubes, guest nonzero destination
mip or complete historical hardware/error behavior is
claimed. The prior asynchronous policy preserves old published bytes until
replacement; exact draw behavior while an upload is outstanding remains open.

## Verification

[Guest ABC fixture](../tests/avm2_stage3d_atf_v2.cpp) independently authors
SWF20/21/24/28/29, both root orders, AUTO/FP11.7/FP11.8/FP13/FP17/FP18 and both engines.
It exercises DXT1 and DXT5, a counted prefix at nonzero ByteArray offset,
old/capped callers, ETC2/EAC v3 pixels, unknown version,
cube flag, bad length and truncated marker; tests mip-tail retention,
local and shared snapshots mutated after enqueue, GC and fresh streamed
readiness in both sync and async forms. Native tests cover raw codec,
queue, graphics sampling and raster contracts.

[Guest adapter](../src/avm2/stage3d_atf.cpp) ·
[Shared wire identifiers](../src/capi/graphics_atf_wire.h) ·
[Parser](../src/capi/graphics_atf_parse.c) ·
[Native C90 fixture](../tests/graphics_atf_extended_fixture.inc).
