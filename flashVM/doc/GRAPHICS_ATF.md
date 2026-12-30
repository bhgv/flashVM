# Raw ATF block import (R14)

[Русский](GRAPHICS_ATF.ru.md) · [C header](../include/flashvm/graphics_atf.h) · [Tutorial](../examples/embedding/graphics_atf/README.md)

Adobe Texture Format bundles alternative GPU encodings of the same mip
chain. The reference graphics device imports the **legacy unversioned raw**
format 3 (opaque DXT1/ETC1/PVRTC1 RGB) or 5 (DXT5, dual ETC1 or PVRTC1 RGBA), with no external decoder or GPU.
See the pinned [Adobe DDS-to-ATF converter](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp)
for framing/face order and [Khronos Data Format, chapter 18](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf)
for BC color and alpha rules. Implementation and fixtures here are original.

The 24-bit BE declared length excludes the first six bytes. The next four
bytes specify face/format flags, width/height exponents <=11 and a positive
mip count within the full chain. Each face is followed by its mip levels,
each containing three length-prefixed raw ranges: DXT, PVRTC, ETC1.
All lengths are validated, including nonempty skipped alternatives.
The decoder prefers a complete DXT representation; for tags 3 and 5, missing DXT in any face/mip permits a complete ETC1 representation. If neither is complete, accept a complete PVRTC1 4bpp representation. Never mix platform mips.
A cube must be square; legacy negative-then-positive face order maps to
the common positive-then-negative face tokens. Pixel rows are decoded in
stored order, clipped to logical dimensions even for 1x1 and 2x2 mips.

The decoder expands RGB565, uses deterministic integer interpolation and
straight RGBA8 (opaque DXT1 including its black fourth selector; BC3 alpha
selectors independent of color). Native GPU-specific rounding can differ. ETC1 follows [Khronos Data Format chapter 21](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf#page=248): individual/differential, flip, two RGB endpoints, eight modifier tables, column-major BE selector planes and component clamp; tag 3 alpha=255. Tag 5 uses two full planes per face/mip, RGB blocks first and alpha blocks second (not interleaved). Alpha is the red channel of the second decoded RGB plane; both planes independently apply the block rules. This layout is corroborated by the [Adobe converter](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp), [OpenFL texture upload](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/textures/Texture.hx) and [OpenFL sampler lowering](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/_internal/AGALConverter.hx). No additional full-size plane allocation. Invalid differential endpoint outside 0..31 is rejected during upload before publication. Probe checks framing and representation completeness, not block contents; guest work charging precedes decoding.
The parser never allocates, and it admits an ATF prefix inside a larger
stable buffer. The upload stages one full destination texture, reads the
old mip tail if necessary, decodes all admitted levels and submits one
failure-atomic provider buffer upload. No intermediate subresource becomes
visible. The caller supplies an explicit scratch cap; retained storage
charges and texture handles do not change. On success a selected MSAA
target is marked dirty for lazy color expansion.

- [fvm_graphics_atf_probe](FVM_GRAPHICS_ATF_PROBE.md): validate metadata and exact prefix.
- [fvm_graphics_texture_upload_atf](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.md): transactional decode/upload.
- [Native test](../tests/graphics_atf.c): independent block bytes, alpha modes, mip tail, cube order, malformed inputs and limits.

Logical DXT1/DXT5 textures require matching ATF; ordinary RGBA can import either as converted RGBA. [AS3 COMPRESSED](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) accepts synchronous and bounded asynchronous raw ATF tag 3 (DXT1, complete ETC1 or complete PVRTC1). [COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) admits raw ATF tag 5 in SWF17/FP11.4 synchronously and asynchronously. Versioned cubes, JPEG XR/LZMA, sparse streaming, historical validation and GPU compressed storage remain open. [Adobe API reference](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA) places COMPRESSED_ALPHA at FP11.4/AIR 3.4 (R23), not FP11.0/SWF13; keep the baseline guest gate unchanged.

[ETC1 test](../tests/graphics_atf_etc_fixture.inc): exact colors for all tables, split modes, cube, 1×1, whole-representation selection and rollback on invalid late mip. [Independent Mesa test](../tests/graphics_atf_etc_mesa.py) compares 32 opaque and 32 dual-plane pixels with GL_OES_compressed_ETC1_RGB8_texture. On Linux with Python 3 and Mesa EGL/GLES2 run:

```sh
python3 flashVM/tests/graphics_atf_etc_mesa.py
```

[Dual ETC1 tests](../tests/graphics_atf_etc_alpha_fixture.inc) cover independent RGB and alpha plane order, red selection, two-block row, cube/mip clipping, incompatible tokens, exact cap and late rollback; [AGAL matching sampler](../tests/graphics_agal_texture_fixture.inc) reuses the same logical DXT5 texture after replacing BC3 with dual ETC1. Mesa llvmpipe: 64/64 exact pixels. Exit 77 means unavailable driver/extension; this is a software GL oracle, not FlashVM hardware backend integration.



## PVRTC1 4bpp (legacy ATF)

The [C90 decoder](../src/capi/graphics_atf_pvrtc.c) follows [Khronos Data Format §24.2](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.html). Eight-byte LE words contain modulation and two RGB5/A4 endpoints. Reflected Morton addressing admits rectangular power-of-two dimensions; interpolate four neighboring words with integer arithmetic, standard modulation and punch-through. Tag 3 forces opaque alpha; tag 5 retains PVRTC alpha. The legacy profile wraps at padded dimensions of at least 8×8 and clips to the logical mip, matching PowerVR SDK. Modern padding interpretation can differ when padding endpoints differ. No extra image allocation or scratch-cap change. PVRTC1 2bpp/PVRTC2 are not admitted.

[Native fixture](../tests/graphics_atf_pvrtc_fixture.inc) checks selectors, RGB/A, rectangular Morton, mip tail, cube, DXT/ETC1/PVRTC precedence, truncation and rollback. [Optional SDK comparison](../tests/graphics_atf_pvrtc_oracle.cpp) matched 387096 RGBA pixels byte-for-byte, all power-of-two dimension pairs 1…64, 12 seeds and both tags. Independent oracle: unmodified PowerVR SDK [commit eadb2b7](https://github.com/powervr-graphics/Native_SDK/tree/eadb2b7a7a5fc2432ead5ee64c6155e11764370c/framework/PVRCore/texture), development-only; not a dependency or bundled source. Build the comparison (Linux LE, PVRTDecompress.cpp/.h from that SDK directory in /tmp/pvr):

```sh
gcc -std=c90 -IflashVM/include -c flashVM/src/capi/graphics_atf_pvrtc.c -o /tmp/pvrtc.o
g++ -std=c++14 -IflashVM/include -I/tmp/pvr flashVM/tests/graphics_atf_pvrtc_oracle.cpp     /tmp/pvr/PVRTDecompress.cpp /tmp/pvrtc.o -o /tmp/pvrtc-oracle
/tmp/pvrtc-oracle
```

Alternatively configure the test build with `-DFVM_PVRTC_SDK_DIR=/tmp/pvr` and build `flashvm_tests_graphics_atf_pvrtc_oracle`. Only this comparison uses C++14. A normal build runs the native decoder fixtures without the external SDK.

## Versioned raw ATF v2/v3 (native 2D, 0.2743)

[ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) is wired to the guest in 0.2773. [Guest v3](SWF29_SUBSET.md#targets) requires effective FP18 since 0.2840.

The native importer also admits raw tags 3 and 5 in v2/v3: marker 255 at
byte 6, version at 7, a 32-bit BE declared body length at 8 (excluding
the first 12 bytes), then tag, dimensions and declared mip count at
12..15. Range lengths are also BE32. V2 has the three legacy slots; v3
adds ETC2 RGB (8 bytes/block) or ETC2 RGBA8 (16 bytes/block). The fourth
slot is structurally checked even when not selected. Since 0.2744, a
complete ETC2 chain is decoded if DXT, ETC1 and PVRTC1 are incomplete. Reserved bytes 3..4 must be zero. No ABI layout change.

Byte 5 can declare a present mip prefix: zero means all declared levels;
bit 0 means only base, otherwise the upper seven bits give the count.
Validate the physical declared chain against dimensions; require every
range in the excluded tail to have zero length. Report the present prefix
in levels/rgba_bytes and preserve the target tail using the existing
transaction. A sparse/nonempty excluded tail is unsupported.
Unknown versions and versioned cubes remain unsupported pending evidence
of their face ordering. No versioned guest admission at SWF13. [ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) is wired in 0.2773; v3 requires SWF29 per [API documentation](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/textures/Texture.html).

Independent framing evidence: Starling Framework [pinned 80a9021](https://github.com/Gamua/Starling-Framework/tree/80a9021dcf47c6494be977c2b6d51b9448dc024a)
[AtfData.as](https://github.com/Gamua/Starling-Framework/blob/80a9021dcf47c6494be977c2b6d51b9448dc024a/starling/src/starling/textures/AtfData.as)
and fixtures. Native probe/upload of the two demo-mobile v2 samples (128×128
and 256×256, present base only; 41072 and 163964 bytes) and tests/fixtures/image.atf
(v3, 64×64, seven mips, 19408 bytes) passed. Third-party files not bundled.
[Original wire regression](../tests/graphics_atf_extended_fixture.inc)
validates prefix length, every truncation, BE sizes, absent/late nonempty
tail, unknown version, ETC2 length, unchanged old pixels, and exact scratch.

## ETC2 RGB and EAC RGBA8 (v3, 0.2744)

The [C90 decoder](../src/capi/graphics_atf_etc2.c) implements
[Khronos Data Format chapter 22](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.html):
individual/differential modes share ETC1 decoding; endpoint overflow selects
T, H or planar mode with their distinct endpoint and distance rules.
For tag 5 the eight-byte EAC alpha block precedes each eight-byte ETC2 RGB
block (interleaved per block, unlike dual ETC1). All eight alpha selectors,
16 modifier tables, zero multiplier and component clipping are supported.
One complete representation is required: DXT > ETC1 > PVRTC1 > ETC2.
Small mips clip to logical dimensions; no additional image allocation.
ETC2 punch-through RGB8A1, EAC R11/RG11 and other tags are excluded.

[Native fixture](../tests/graphics_atf_etc2_fixture.inc) verifies the new
modes, alpha order, two-block rows, small mips, exact scratch and late
malformed-range rollback; [AGAL fixture](../tests/graphics_agal_texture_fixture.inc)
checks compatibility with logical DXT5 and rejection of DXT1.
[Independent Mesa test](../tests/graphics_atf_etc2_mesa.py) compares
524288 RGBA pixels exactly across eight 256×256 images and five color
modes (16346/13484/978/1036/924 blocks). Linux, GCC, Python 3 and
Mesa EGL/GLES3 (llvmpipe); software oracle, not physical GPU acceptance:

```sh
gcc -std=c90 -pedantic-errors -Wall -Wextra -Werror -IflashVM/include -fPIC -shared flashVM/src/capi/graphics_atf_etc.c flashVM/src/capi/graphics_atf_etc2.c -o /tmp/libetc2.so
python3 flashVM/tests/graphics_atf_etc2_mesa.py /tmp/libetc2.so
```

## Independent decoded images (0.2747)

Decode a validated prefix into immutable owned CPU bytes with
[fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.md), independent
of a device and worker-safe for stable input. Query
[fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.md), transfer ownership
with host synchronization, then
[fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md)
on the device owner. Full chains need no extra scratch and no read callback;
partial chains require one full destination temporary copy and merge the
current per-face mip tails. Destroy through
[fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md).
Original input can be released after decode; no provider pointer or VM reference
is retained, and image can be published to different matching devices. The
decoded pixel cap excludes fixed descriptor/allocator/stack. This is a
building block for asynchronous guest uploads; the owner bridge is described below.

[Tests](../tests/graphics_atf_image_fixture.inc) use two POSIX worker threads,
all admitted codecs, exact bounds, foreign/expired handles, cube tails and
input lifetime. [Independent callback mock](../tests/graphics_atf_image_provider_fixture.inc)
checks zero scratch, absent/failed reads and failed writes before retry.

## 0.2752 — Native mip-range publication

[Range API](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.md): an independent ATF based at the selected mip is published to all faces, preserving both head and tail. Partial coverage stages one full destination read/copy; full coverage needs zero scratch. Base MSAA samples survive lower mip updates. Not sparse ATF framing or guest streaming.

## Background CPU queue (0.2748)

[Create](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) one persistent native worker with
count (1–1024) and aggregate payload caps. [Submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.md)
probes framing and copies only the declared prefix; input may immediately be
modified/freed. Each job reserves encoded_bytes + rgba_bytes until transfer
or cancellation cleanup; fixed descriptors, thread stack and allocator overhead
are excluded. [Poll](FVM_GRAPHICS_ATF_QUEUE_POLL.md) returns FIFO completions by
ticket without waiting for decoding; distinguish delivery status from codec
status. [Cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.md) suppresses completion,
allowing an active codec to finish privately. [Destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.md)
discards remaining work and joins the active worker. Transferred images survive
the queue and must be published on the device owner. API calls are serialized
by one owner; no worker callbacks, VM or GPU access.

[Runnable C90 tutorial](../examples/embedding/graphics_atf_queue/README.md) ·
[Regression](../tests/graphics_atf_queue.c). This native queue remains VM-independent; since 0.2750 the [Stage3D guest bridge](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) uses it for owner textureReady/error delivery. Asynchronous GPU transfer is separate and remains open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_image_decode` | function | [include/flashvm/graphics_atf.h:103](../include/flashvm/graphics_atf.h#L103) |
| `fvm_graphics_atf_image_destroy` | function | [include/flashvm/graphics_atf.h:120](../include/flashvm/graphics_atf.h#L120) |
| `fvm_graphics_atf_image_info` | function | [include/flashvm/graphics_atf.h:113](../include/flashvm/graphics_atf.h#L113) |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:60](../include/flashvm/graphics_atf.h#L60) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:83](../include/flashvm/graphics_atf.h#L83) |
| `fvm_graphics_texture_upload_atf_image` | function | [include/flashvm/graphics_atf.h:134](../include/flashvm/graphics_atf.h#L134) |
<!-- source-links:end -->
