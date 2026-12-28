# Context3DTextureFormat: versioned texture formats

[Русский](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md) · [Texture factories](AVM2_STAGE3D_TEXTURES.md) ·
[AVM2 profiles](AVM2_API_PROFILE.md) · [Native ATF](GRAPHICS_ATF.md)

`flash.display3D.Context3DTextureFormat` supplies read-only string constants
for the Stage3D texture factories. As of FlashVM 0.2755:

| Constant | Exact value | Minimum effective API | Storage/transfer |
| --- | --- | --- | --- |
| BGRA | bgra | FP11.0 / SWF13 | RGBA8, ordinary pixel upload, optional RTT |
| COMPRESSED | compressed | FP11.0 / SWF13 | Logical DXT1, legacy raw ATF tag 3 |
| COMPRESSED_ALPHA | compressedAlpha | FP11.4 / SWF17 | Logical DXT5, legacy raw ATF tag 5 |

The alpha name corresponds to [Adobe FP11.4/AIR 3.4](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA).
The declaring caller's effective profile controls admission for constant
read, `hasOwnProperty`, `in`, factory strings and compressed upload.
The constant is not enumerable and cannot be changed. Older callers
cannot bypass admission with a literal `"compressedAlpha"` or a newer
caller's texture on the same device. Missing alpha reads/writes raise
ReferenceError; disabled format factory/upload raises ArgumentError.
An explicit FP11.3 profile on a SWF17 context does not admit alpha.

Both compressed formats require optimizeForRenderToTexture=false.
Width/height are powers of two in 1..2048, cube faces are square;
the entire zero-filled mip chain is reserved and charged at creation.
Both formats reject ordinary pixel uploads and RTT. Native logical
encoding is validated against AGAL sampling. Storage remains straight
RGBA8; physical GPU compressed storage/transfer is not implemented.

## Example

In SWF17/FP11.4, with a live Context3D and ByteArray containing a complete
legacy ATF tag 5 at offset zero:

```actionscript
import flash.display3D.Context3DTextureFormat;
import flash.display3D.textures.Texture;
import flash.events.Event;

var t:Texture = ctx.createTexture(2, 2, Context3DTextureFormat.COMPRESSED_ALPHA, false);
t.addEventListener(Event.TEXTURE_READY, function(e:Event):void {
    trace("alpha texture published");
});
t.uploadCompressedTextureFromByteArray(data, 0, true);
```

The example is illustrative; the self-contained ABC regression does not
require ASC and checks the same operations in both engines. The
[upload contract](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md)
describes ownership, cancellation, limits and failure; native v2/v3
framing, streaming levels, JPEG XR/LZMA and historical player acceptance
remain open for guest code.

[ABC test](../tests/avm2_stage3d_atf_alpha.cpp) ·
[Constant](../src/avm2/stage3d_texture_members.cpp) ·
[Factory](../src/avm2/stage3d_textures.cpp) · [Upload](../src/avm2/stage3d_atf.cpp).

[ATF v2 for SWF21+](AVM2_STAGE3D_ATF_V2.md) wired in 0.2773; COMPRESSED_ALPHA keeps its separate gate.
