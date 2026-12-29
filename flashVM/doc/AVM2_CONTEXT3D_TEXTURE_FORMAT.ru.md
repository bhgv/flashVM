# Context3DTextureFormat: версионные форматы текстур

[English](AVM2_CONTEXT3D_TEXTURE_FORMAT.md) · [Фабрики текстур](AVM2_STAGE3D_TEXTURES.ru.md) ·
[Профили AVM2](AVM2_API_PROFILE.ru.md) · [Нативный ATF](GRAPHICS_ATF.ru.md)

`flash.display3D.Context3DTextureFormat` предоставляет неизменяемые
строковые константы фабрикам текстур Stage3D. В FlashVM 0.2829:

| Константа | Точное значение | Минимальный эффективный API | Хранилище/загрузка |
| --- | --- | --- | --- |
| BGRA | bgra | FP11.0 / SWF13 | RGBA8, обычная загрузка пикселей, возможен RTT |
| COMPRESSED | compressed | FP11.0 / SWF13 | Логическая DXT1, старый raw ATF 3 |
| COMPRESSED_ALPHA | compressedAlpha | FP11.4 / SWF17 | Логическая DXT5, старый raw ATF 5 |
| RGBA_HALF_FLOAT | rgbaHalfFloat | FP14 / SWF25 | [Standard CPU · RGBA16F](#half) |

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

<a id="half"></a>
## RGBA_HALF_FLOAT · 0.2829

Статическая константа доступна при эффективном FP14 в SWF25. Чтение,
`in`, `hasOwnProperty` и запрет записи проверяют API вызывающего.
Для создания нужен [явно включённый Standard](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md).
Фабрики Texture и CubeTexture принимают строку `rgbaHalfFloat`, стороны
степени двойки 1–2048, квадрат для куба, streamingLevels=0. Цепочка mip
занимает восемь байт на тексель в бюджете устройства. RectangleTexture
и загрузка ATF этот формат не принимают.

Для `uploadFromByteArray` передайте абсолютное смещение в байтах и
плотный уровень RGBA из четырёх little-endian binary32 на тексель.
Для куба перед уровнем укажите номер грани 0–5. Текущие position и endian
не меняются. Видимый диапазон должен содержать весь уровень. Преобразование
сохраняет знак нуля, округляет к ближайшему чётному и отвергает NaN,
бесконечность и модуль выше 65504. При отказе прежняя грань сохраняется.
`uploadFromBitmapData` требует точных размеров уровня и нормирует каждый
канал straight RGBA8 делением на 255. Вызовы синхронные, на потоке владельца.

В `setTextureAt` доступны fs0–15. Для рисования настройте backbuffer,
выберите нулевой mip через `setRenderToTexture`, очистите поверхность,
вызовите `drawTriangles` и восстановите backbuffer. Пробы 1/2/4/8 занимают
по восемь байт цвета и при включении четыре байта глубины. При одной
пробе цвет хранится в самой текстуре. Clear использует нормированный
восьмибитный цвет. Шейдер может записывать отрицательные значения и HDR.
Старый фильм не получает возможности создавать, загружать, привязывать
и рисовать в half-текстуру через заимствованный объект.

```actionscript
var t:Texture = ctx.createTexture(1, 1, Context3DTextureFormat.RGBA_HALF_FLOAT, false);
var data:ByteArray = new ByteArray();
data.endian = Endian.LITTLE_ENDIAN;
data.writeFloat(-2);
data.writeFloat(0.5);
data.writeFloat(2);
data.writeFloat(1);
t.uploadFromByteArray(data, 0);
ctx.setTextureAt(15, t);
```

[Context3DTextureFormat](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DTextureFormat.html) ·
[Texture](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/textures/Texture.html) ·
[ABC](../tests/avm2_stage3d_standard.cpp) · [CPU](../src/capi/graphics_half.c).

[FP16 Standard Constrained](SWF27_SUBSET.ru.md#limited) использует общий бюджет Standard с отдельным профилем одного выхода. По ссылке приведены пределы регистров и текстур.
