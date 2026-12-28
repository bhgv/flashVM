# Stage3D RectangleTexture (FP11.8 / SWF21)

[English](AVM2_RECTANGLE_TEXTURE.md) · [Stage3D](AVM2_STAGE3D.ru.md) ·
[Обычные текстуры](AVM2_STAGE3D_TEXTURES.ru.md) · [R24](SWF24_SUBSET.ru.md)

FlashVM 0.2777 реализует подмножество BGRA эталонного CPU-профиля baseline:
`flash.display3D.textures.RectangleTexture`, закрытый наследник TextureBase.
Класс и фабрика требуют FP11.8 (SWF21) исполняемого фильма. Нативный ресурс
владеет общей записью устройства; интерпретатор и JIT используют один код.

## API AS3

| Метод | Договор |
| --- | --- |
| `Context3D.createRectangleTexture(width:int,height:int,format:String,optimizeForRenderToTexture:Boolean):RectangleTexture` | Стороны 1..2048, целые произвольные (включая NPOT). Формат `"bgra"`, обе подсказки оптимизации. Четыре обязательных аргумента. В данной реализации профиль baseline. |
| `RectangleTexture.uploadFromBitmapData(source:BitmapData):void` | Живой bitmap точного размера; копия байтов straight RGBA8. |
| `RectangleTexture.uploadFromByteArray(data:ByteArray,byteArrayOffset:uint):void` | Полная копия плотного BGRA8 с абсолютного смещения. Преобразование в RGBA8 без изменения position/endian, включая снимки shared ByteArray. |
| `TextureBase.dispose():void` | Освобождение ресурса, отсоединение слотов и активной цели. Повторный dispose безопасен. |

Прямой конструктор запрещён. В отличие от Texture/CubeTexture, имеется
ровно одна грань и один уровень, без параметра mip, сжатой загрузки и
streaming. Признак прямоугольника сохраняется даже для степени двойки.
Прежняя фабрика Texture по-прежнему требует POT. Дополнительные mip не
выделяются.

Текстура занимает один слот и ровно width × height × 4 удерживаемых байтов,
до дополнительного depth/multisample. Создание и загрузки учитываются
в существующих бюджетах работы и ByteArray: [лимиты](SWF_HOST_LIMITS.ru.md).
Неверный размер/формат отклоняется до выделения; старые и чужие токены,
неверные размеры источника отклоняются. BaselineConstrained не создаёт
прямоугольник. Чтение, отражение и связанные функции сохраняют версионный
допуск. Старый вызывающий не загружает и не привязывает заимствованный
RectangleTexture через setTextureAt/setRenderToTexture. Для некоторых
скрытых членов статус VM вместо точного исторического исключения.

## Рендеринг

Обычные `setTextureAt`, `setRenderToTexture`, `setRenderToBackBuffer`,
`drawTriangles`. Эталонный рендерер использует нормированные координаты,
nearest или linear, clamp по обеим осям и отсутствие mip. Repeat или
mip-фильтрация отклоняются при предварительной проверке AGAL, до
изменения framebuffer или выполнения шейдера. Обратная связь при чтении
своей цели по-прежнему запрещена. Подсказка оптимизации не влияет на
физическую стратегию памяти.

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
// Для инструкции AGAL tex необходимы <2d,clamp,linear,nomip>.
ctx.setTextureAt(0, null);
tex.dispose();
```

Нужен живой baseline Context3D и настроенный backbuffer.
Упакованные 16-битные форматы, реальный baselineExtended/4096,
аппаратные текстуры и точность исторических исключений остаются открыты.

## Проверки и реализация

[Гостевой ABC](../tests/avm2_stage3d_rectangle.cpp): 80 комбинаций SWF20–24,
API-потолков, порядков корней и движков; статический и динамический допуск,
иерархия типов, связанные фабрики, арность, реальное BGRA-преобразование,
BitmapData, GC, привязка и NPOT-цель.
[Нативный тест C90](../tests/graphics_rectangle_texture.c): разметка
одного уровня, прежний POT-контракт, отказ ATF (прямой и decoded image),
clamp/no-mip, индексированная отрисовка, откат, потеря и удаление ресурсов.

[Фабрика и загрузки](../src/avm2/stage3d_textures.cpp) ·
[Допуск и арность](../src/avm2/stage3d_texture_members.cpp) ·
[Разметка](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.ru.md) ·
[Создание](FVM_GRAPHICS_TEXTURE_CREATE_RECTANGLE.ru.md) ·
[Признак](FVM_GRAPHICS_TEXTURE_IS_RECTANGLE.ru.md) ·
[Проверка AGAL](../src/capi/agal_sample.c).

Исторические справочники:
[Context3D](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html) ·
[RectangleTexture](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/textures/RectangleTexture.html).
