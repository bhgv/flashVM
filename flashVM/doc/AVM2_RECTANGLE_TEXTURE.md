# Stage3D RectangleTexture (FP11.8 / SWF21)

[Русский](AVM2_RECTANGLE_TEXTURE.ru.md) · [Stage3D](AVM2_STAGE3D.md) ·
[Ordinary textures](AVM2_STAGE3D_TEXTURES.md) · [R24](SWF24_SUBSET.md)

FlashVM 0.2777 implements the baseline CPU BGRA subset of
`flash.display3D.textures.RectangleTexture`, a sealed TextureBase descendant.
The class and factory require the executing movie's API to reach FP11.8
(SWF21). Native resources remain under the same owner lease and the
interpreter and JIT use the same implementation.

## AS3 API

| Method | Contract |
| --- | --- |
| `Context3D.createRectangleTexture(width:int,height:int,format:String,optimizeForRenderToTexture:Boolean):RectangleTexture` | Both dimensions 1..2048 in baseline (up to 4096 with [explicit CPU baselineExtended](AVM2_STAGE3D_EXTENDED.md)), arbitrary integer dimensions (including NPOT). Use `"bgra"`; either optimization hint. Four required arguments. Baseline context only in this implementation. |
| `RectangleTexture.uploadFromBitmapData(source:BitmapData):void` | Exact size, live bitmap; copy its straight RGBA8 bytes. |
| `RectangleTexture.uploadFromByteArray(data:ByteArray,byteArrayOffset:uint):void` | Copy full packed BGRA8 at an absolute byte offset. Convert to RGBA8 without changing position/endian, also for the shared-byte snapshot path. |
| `TextureBase.dispose():void` | Release the resource, detach texture slots and the render target if necessary. Repeat disposal safe. |

Direct construction is rejected. Unlike Texture/CubeTexture, RectangleTexture
has exactly one level and one face, no mip argument, compressed upload
method or streaming. The rectangle identity persists even if both dimensions
happen to be powers of two. Ordinary Texture creation still requires POT
dimensions. No additional mip storage is allocated.

The texture consumes one resource slot and exactly width × height × 4
retained bytes, before optional reference depth/multisampling storage.
Creation and uploads are charged under the existing execution and ByteArray
budgets: see [limits](SWF_HOST_LIMITS.md). Invalid size or format fails
before allocation; stale/foreign resources and wrong source sizes fail.
BaselineConstrained cannot create these textures. Read, reflection, method
calls, and borrowed bound functions retain the version gate. An old caller
cannot upload or bind a borrowed RectangleTexture through setTextureAt or
setRenderToTexture. Some hidden members return missing/unsupported VM
status rather than the historical exception.

## Rendering

Use normal `setTextureAt`, `setRenderToTexture`, `setRenderToBackBuffer`
and `drawTriangles`. The reference renderer uses normalized texture
coordinates, nearest or bilinear filtering, clamp on both axes, and no
mip filter. Sampling with repeat or any mip filter is rejected during
AGAL preflight; it does not change the framebuffer or run the shader.
Feedback from a sampled slot to the same destination remains invalid.
The optimization hint does not change the physical memory strategy.

```actionscript
import flash.display.BitmapData;
import flash.display3D.Context3DTextureFormat;
import flash.display3D.textures.RectangleTexture;

var tex:RectangleTexture =
    ctx.createRectangleTexture(3, 5, Context3DTextureFormat.BGRA, true);
tex.uploadFromBitmapData(new BitmapData(3, 5, true, 0xff208040));
ctx.setRenderToTexture(tex);
ctx.clear(0, 0.5, 0, 1);
ctx.setRenderToBackBuffer();
ctx.setTextureAt(0, tex);
// A matching AGAL texture instruction must use <2d,clamp,linear,nomip>.
ctx.setTextureAt(0, null);
tex.dispose();
```

Requires a live baseline Context3D with configured back buffer.
Packed 16-bit formats and hardware baselineExtended support,
hardware-provider texture objects and historical exception parity
remain open; they are not claimed by this slice.

## Verification and implementation

[Guest ABC tests](../tests/avm2_stage3d_rectangle.cpp): 80 SWF20–24
combinations, API caps, both root orders and engines; static and dynamic
class admission, type hierarchy, bound factory calls, upload arity,
real BGRA conversion, bitmap upload, GC, binding and NPOT RTT.
[Native C90 test](../tests/graphics_rectangle_texture.c): one-level layout,
legacy POT contract, ATF rejection (direct and decoded image), clamp/no-mip,
actual indexed draw, rollback, context loss and disposal.

[Factory and uploads](../src/avm2/stage3d_textures.cpp) ·
[Admission and method arity](../src/avm2/stage3d_texture_members.cpp) ·
[Native layout](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.md) ·
[Native creation](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.md) ·
[Native identity](FVM_GRAPHICS_TEXTURE_IS_RECTANGLE.md) ·
[AGAL preflight](../src/capi/agal_sample.c).

Historical API references:
[Context3D](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html) ·
[RectangleTexture](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/textures/RectangleTexture.html).
