# Texture / CubeTexture.uploadCompressedTextureFromByteArray

[Русский](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md)

```actionscript
texture.uploadCompressedTextureFromByteArray(data:ByteArray,
    byteArrayOffset:uint, async:Boolean = false):void
```

SWF13/FP11.0 synchronous owner-thread call. texture must be created with Context3DTextureFormat.COMPRESSED and optimizeForRenderToTexture=false. data is a live ByteArray, byteArrayOffset the absolute offset of legacy raw ATF tag 3 (complete DXT1, ETC1 or PVRTC1) in the accessible range. async must be false. position and endian remain unchanged, source is not retained. Base dimensions, faces and mip count are checked, mip tail retained. TypeError: wrong source; RangeError: out-of-range offset; ArgumentError: malformed/unsupported format, incompatible texture or async=true; Error: disposed texture/context. Failure leaves bytes unchanged; budget exhaustion may stop the VM operation. Input, decoding and full temporary copy are charged to the work budget. No streaming, COMPRESSED_ALPHA (introduced in [FP11.4/AIR 3.4](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA), R23; native tag 5 is not exposed here), JPEG XR/LZMA or GPU compressed storage. See [fvm_graphics_texture_upload_atf](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.md) · [Stage3D](AVM2_STAGE3D_TEXTURES.md) · [AS3](../examples/actionscript/swf13_stage3d_atf/README.md).


Native v2/v3 2D support does not change this baseline guest method: extended headers are refused before decoding.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:83](../include/flashvm/graphics_atf.h#L83) |
<!-- source-links:end -->
