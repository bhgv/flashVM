# Texture / CubeTexture.uploadCompressedTextureFromByteArray

[English](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md)

```actionscript
texture.uploadCompressedTextureFromByteArray(data:ByteArray,
    byteArrayOffset:uint, async:Boolean = false):void
```

SWF13/FP11.0: синхронный вызов в потоке владельца. texture создана с Context3DTextureFormat.COMPRESSED и optimizeForRenderToTexture=false. data — живой ByteArray, byteArrayOffset — абсолютное смещение старого raw ATF 3 (полный DXT1, ETC1 либо PVRTC1) в доступном диапазоне. async обязан быть false. position и endian не меняются, исходник не удерживается. Размеры, грани и число уровней проверяются, mip-хвост сохраняется. Ошибки: TypeError — неверный источник; RangeError — смещение вне диапазона; ArgumentError — неверный формат/структура, несовместимая текстура или async=true; Error — удалённая текстура/контекст. При отказе содержимое неизменно; исчерпание бюджета может остановить VM. Вход, декодирование и полная временная копия учитываются в бюджете. Нет потоковой загрузки, COMPRESSED_ALPHA (появился в [FP11.4/AIR 3.4](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA), R23; нативный тег 5 здесь не допускается), JPEG XR/LZMA или GPU-сжатия. См. [fvm_graphics_texture_upload_atf](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.ru.md) · [Stage3D](AVM2_STAGE3D_TEXTURES.ru.md) · [AS3](../examples/actionscript/swf13_stage3d_atf/README.ru.md).


Нативная поддержка v2/v3 2D не меняет этот базовый гостевой метод: расширенный заголовок отклоняется до декодирования.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:83](../include/flashvm/graphics_atf.h#L83) |
<!-- source-links:end -->
