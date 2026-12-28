# Stage3D progressive texture mip residency (FP11.3 / SWF16)

[Русский](AVM2_STAGE3D_STREAMING.ru.md) · [Textures](AVM2_STAGE3D_TEXTURES.md) ·
[Compressed upload](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md) ·
[Reference sampling](GRAPHICS_SAMPLER.md) · [Roadmap](SWF13_3D_ROADMAP.md)

Version 0.2771 closes a deferred part of R22/R23 in the reference CPU device.
The extra optional argument is available starting with FP11.3 and SWF16
([Adobe ActionScript developer guide](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf)).
Both the declaring movie and the calling domain's effective API profile matter.

| Method | FP11.0–11.2 | FP11.3+ |
| --- | --- | --- |
| `createTexture(width:int, height:int, format:String, optimizeForRenderToTexture:Boolean[, streamingLevels:int=0])` | 4 arguments | 4 or 5 arguments |
| `createCubeTexture(size:int, format:String, optimizeForRenderToTexture:Boolean[, streamingLevels:int=0])` | 3 arguments | 3 or 4 arguments |

The bound method's length and argument checking follow the effective caller
profile. Extra arguments are rejected in older callers even on a newer Stage.
The existing format/profile gates remain independent.

## Bounded CPU policy

- Zero or omission retains the previous non-streamed texture contract,
  including zero-filled storage. For positive values, the permitted threshold
  is at most floor(log2(min(width,height))); negative or excessive values are
  rejected before allocation. The shorter side bounds this implementation.
- A texture becomes usable for sampling when at least one uploaded level is
  at or finer than the threshold. For cubes this means the same level has
  arrived on **all six faces**. Neither allocation nor failed upload marks
  a level present. Sampling or drawing with an unready referenced texture
  fails explicitly.
- Once ready, no-mip filtering uses the finest present level. Nearest mip
  chooses the closest resident index (ties choose the coarser one); linear
  mip interpolates between actual bounding indices, not zero-filled holes.
  Outside the resident range both modes use its nearest edge.
- Full upload of a bitmap/byte range and successful synchronous or owner
  publication of asynchronous ATF each record the exact affected levels
  after native storage succeeds. Native sparse ATF publication also records
  the exact range. Guest compressed upload still begins at mip zero and
  accepts legacy formats and [ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md). Async byte snapshots,
  generation/ownership checks and existing error events are unchanged.
- Positive streaming is incompatible with the optimization-for-render-target
  hint or use as a render target in this subset. The full logical RGBA8
  storage, device byte/slot budgets, mip-chain cap and CPU provider remain.

This is progressive **sampling**, not partial physical GPU allocation or
a GPU transfer queue. Historical uninitialised texture behavior, hardware
capabilities, exact rectangular-streaming limits, guest ATF v3,
guest sparse compressed uploads and device acceptance remain open.

## Example

```actionscript
// SWF16+ with FP11.3+ effective caller.
var t:Texture = ctx.createTexture(8, 8, Context3DTextureFormat.BGRA, false, 2);
t.uploadFromBitmapData(new BitmapData(2, 2, true, 0xff336699), 2);
// Usable at mip 2; progressively provide finer levels.
t.uploadFromBitmapData(new BitmapData(8, 8, true, 0xff112233), 0);
ctx.setTextureAt(0, t);
```

[Guest admission](../src/avm2/stage3d_texture_members.cpp) ·
[Creation](../src/avm2/stage3d_textures.cpp) ·
[Native residency](../src/capi/graphics_streaming.c) ·
[Sampler](../src/capi/graphics_sampler.c) · [ATF publication](../src/capi/graphics_atf_image_upload.c).
[Original ABC test](../tests/avm2_stage3d_streaming.cpp) uses mixed SWF15/16
domains in both orders, interpreter and actual native JIT, cube uploads,
synchronous/asynchronous compressed data and negative cases.
[Strict C90 native regression](../tests/graphics_texture_streaming.c)
checks sparse interpolation, reference AGAL sampling, preflight,
failed publication and render-target exclusion.
