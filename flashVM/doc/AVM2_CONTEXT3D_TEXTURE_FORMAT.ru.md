# Context3DTextureFormat: версионные форматы текстур

[English](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) · [Фабрики текстур](AVM2_STAGE3D_TEXTURES.ru.md) ·
[Профили AVM2](AVM2_API_PROFILE.ru.md) · [Нативный ATF](GRAPHICS_ATF.ru.md)

`flash.display3D.Context3DTextureFormat` предоставляет неизменяемые
строковые константы фабрикам текстур Stage3D. В FlashVM 0.2755:

| Константа | Точное значение | Минимальный эффективный API | Хранилище/загрузка |
| --- | --- | --- | --- |
| BGRA | bgra | FP11.0 / SWF13 | RGBA8, обычная загрузка пикселей, возможен RTT |
| COMPRESSED | compressed | FP11.0 / SWF13 | Логическая DXT1, старый raw ATF 3 |
| COMPRESSED_ALPHA | compressedAlpha | FP11.4 / SWF17 | Логическая DXT5, старый raw ATF 5 |

Константа альфы соответствует [Adobe FP11.4/AIR 3.4](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA).
Допуск определяет эффективный профиль объявляющего вызывающего фильма:
для чтения, `hasOwnProperty`, `in`, строк фабрики и сжатой загрузки.
Константа неперечисляемая и неизменяемая. Старый вызывающий не обходит
допуск через буквальную строку `"compressedAlpha"` или текстуру нового
фильма на том же устройстве. Чтение/запись отсутствующей альфа-константы
вызывает ReferenceError, недопустимый формат фабрики/upload — ArgumentError.
Явный профиль FP11.3 в SWF17 также не допускает альфу.

Для обоих сжатых форматов optimizeForRenderToTexture=false.
Ширина/высота — степени двойки от 1 до 2048, грани куба квадратные.
При создании резервируется и учитывается полная обнулённая mip-цепочка.
Оба формата отклоняют обычную загрузку пикселей и RTT. Логическая кодировка
проверяется при выборке AGAL. Хранилище остаётся straight RGBA8;
физическое GPU-сжатое хранилище/передача не реализованы.

## Пример

В SWF17/FP11.4, при живом Context3D и ByteArray с полным старым ATF 5
по смещению 0:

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

Пример иллюстративный; самостоятельный ABC-тест не требует ASC и
проверяет те же операции в обоих движках. [Контракт загрузки](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md)
описывает владение, отмену, лимиты и отказы; нативная разметка v2/v3,
потоковые уровни, JPEG XR/LZMA и историческая приёмка остаются открыты
для гостевого кода.

[ABC-тест](../tests/avm2_stage3d_atf_alpha.cpp) ·
[Константа](../src/avm2/stage3d_texture_members.cpp) ·
[Фабрика](../src/avm2/stage3d_textures.cpp) · [Загрузка](../src/avm2/stage3d_atf.cpp).

[ATF v2 для SWF21+](AVM2_STAGE3D_ATF_V2.ru.md) подключён в 0.2773; допуск COMPRESSED_ALPHA сохранён независимо.
