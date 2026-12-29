# Stage3D textures (SWF13+ / FP11.0+ staging)

**0.2829 · SWF25 Standard** — [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.md#half) in slots fs0–15 and as a 2D or cube target. The following reference describes baseline.

[Русский](AVM2_STAGE3D_TEXTURES.ru.md) · [Stage3D lifecycle](AVM2_STAGE3D.md) ·
[Native layout and storage](GRAPHICS_TEXTURE.md) ·
[Source-built tutorial](../examples/actionscript/swf13_stage3d/README.md)

[RectangleTexture (FP11.8+)](AVM2_RECTANGLE_TEXTURE.md).

## Architecture and purpose

An AS3 application may prepare 2D and cube texture data before a rendering
pipeline exists. This R14 slice exposes sealed `TextureBase`, `Texture` and
`CubeTexture` types in `flash.display3D.textures`. TextureBase is a dispatcher
base and cannot be constructed directly. The live Context3D owns a common
graphics device; its native lease holds textures independently of managed
GC sweep order. There is no second implementation for JIT or a guest pointer
in generated machine code. A texture is RGBA8 storage for shader sampling; only an ordinary texture may be a scoped render target.

A texture occupies one native storage slot and shares the current device
budget (32 MiB logical bytes, 256 slots, including surfaces and geometry).
The exact mip-chain size is checked by [fvm_graphics_texture_layout](FVM_GRAPHICS_TEXTURE_LAYOUT.md)
before allocation and charged to the current execution work budget. Mip
dimensions halve separately to 1; full storage starts cleared to zero.
Only resources associated with the current Context3D are usable, even if a
new context reuses the same numerical token.

## Reference

Classes and methods below require at least SWF 13 and FP11.0. Admission is synchronous
on the context owner. Only the listed signatures are supported. [Format admission](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) extends COMPRESSED_ALPHA to SWF17/FP11.4 only, including createCubeTexture.

| Method | Parameters and behavior |
| --- | --- |
| `Context3D.createTexture(width:int, height:int, format:String, optimizeForRenderToTexture:Boolean):Texture` | Positive power-of-two dimensions 1..2048 (RGBA8 up to 4096 with [explicit CPU baselineExtended](AVM2_STAGE3D_EXTENDED.md)), width and height in pixels. Use `Context3DTextureFormat.BGRA` ("bgra") and either optimization hint or COMPRESSED ("compressed") with false (logical DXT1). Allocates the whole mip chain. |
| `Context3D.createCubeTexture(size:int, format:String, optimizeForRenderToTexture:Boolean):CubeTexture` | Same rules, six square faces of size × size. |
| `Texture.uploadFromBitmapData(source:BitmapData, miplevel:uint=0):void` | Source must be live and exactly the selected mip size. Uses the writable bitmap's straight RGBA8 bytes. |
| `Texture.uploadFromByteArray(data:ByteArray, byteArrayOffset:uint, miplevel:uint=0):void` | Absolute byte offset; copy a complete mip from packed BGRA bytes. |
| `CubeTexture.uploadFromBitmapData(source:BitmapData, side:uint, miplevel:uint=0):void` | Same bitmap rule, side selects one of six faces, 0..5. |
| `CubeTexture.uploadFromByteArray(data:ByteArray, byteArrayOffset:uint, side:uint, miplevel:uint=0):void` | Same byte rule, explicit face. |
| `Texture/CubeTexture.uploadCompressedTextureFromByteArray(data:ByteArray, byteArrayOffset:uint, async:Boolean=false):void` | [Legacy raw ATF tag 3 (DXT1/ETC1/PVRTC1)](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md); synchronous or bounded asynchronous whole encoded chain; textureReady on owner publication. |
| `TextureBase.dispose():void` | Immediately release the staging allocation; repeated calls, including after context retirement, are safe. Unreachable wrappers are released by GC. |

The default mip level is zero. Side 0..5 is the conventional +X, −X, +Y,
−Y, +Z, −Z order; [reference sampling orientation](GRAPHICS_SAMPLER.md) is implemented and pixel-tested.
ByteArray source is exactly four bytes per pixel, in B,G,R,A order, rows
tightly packed. The adapter swaps R and B to the native RGBA8 representation
without alpha transformation. Endian and position do not affect or change
during this operation. BitmapData uses its own writable pixels, not a
presentation snapshot frozen by lock. No source object or pointer is
retained. Upload does not generate other mip levels.

Invalid dimension, mip, face, short byte range or wrong bitmap dimensions
raises RangeError. Wrong/null source raises TypeError; a disposed bitmap or
unimplemented storage format raises ArgumentError. An upload to a
disposed texture or context raises Error. Failure leaves earlier bytes
unchanged. Device memory or execution budget exhaustion may fail the VM
operation explicitly. `COMPRESSED` supports synchronous and bounded asynchronous legacy raw ATF tag 3 (DXT1/ETC1/PVRTC1); ordinary pixel uploads and RTT are unsupported. SWF17/FP11.4 adds [COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) with raw ATF tag 5 (DXT5/dual ETC1/PVRTC1 RGBA). FP11.3 adds [Progressive mip residency](AVM2_STAGE3D_STREAMING.md). [ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) supported for 2D in 0.2773. No guest ATF v3, implicit resize, premultiplied-alpha compatibility claim,
physical GPU is provided. [setTextureAt and AGAL tex](AVM2_CONTEXT3D_SET_TEXTURE_AT.md) sample RGBA8 on the CPU. [Render targets](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) draw into mip zero.

## Example

```actionscript
var t:Texture = ctx.createTexture(2, 2, Context3DTextureFormat.BGRA, false);
var b:BitmapData = new BitmapData(2, 2, true, 0xff123456);
t.uploadFromBitmapData(b); // mip 0 — 16 bytes
var bytes:ByteArray = new ByteArray();
bytes.writeByte(3);
bytes.writeByte(2);
bytes.writeByte(1);
bytes.writeByte(4);
t.uploadFromByteArray(bytes, 0, 1); // mip 1 — RGBA(1,2,3,4)
b.dispose();
t.dispose();
```

The [complete SWF fixture](../examples/actionscript/swf13_stage3d/Stage3DMovie.as)
and [C++98 runner](../tests/avm2_stage3d.cpp) exercise exact provider bytes,
zero-filled untouched mips, inheritance, failure rollback, disposal and
context recreation in both execution engines. They require actual native
JIT entries with zero fallback. [Implementation](../src/avm2/stage3d_textures.cpp)
uses [native texture upload](FVM_GRAPHICS_TEXTURE_UPLOAD.md).

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.md) — explicit opt-in, RGBA8 2D/NPOT up to 4096 and 13 mips; no cube/ATF or GPU expansion.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:159](../include/flashvm/graphics_texture.h#L159) |
<!-- source-links:end -->
