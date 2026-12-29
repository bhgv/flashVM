# Текстуры Stage3D (SWF13+ / FP11.0+, staging)

**0.2829 · SWF25 Standard** — [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md#half) в слотах fs0–15 и в качестве цели 2D или куба. Ниже описан базовый профиль.

[English](AVM2_STAGE3D_TEXTURES.md) · [Жизненный цикл Stage3D](AVM2_STAGE3D.ru.md) ·
[Нативная разметка и хранилище](GRAPHICS_TEXTURE.ru.md) ·
[Учебный пример из исходников](../examples/actionscript/swf13_stage3d/README.ru.md)

[RectangleTexture (FP11.8+)](AVM2_RECTANGLE_TEXTURE.ru.md).

## Архитектура и назначение

Приложение AS3 может подготовить данные двумерных и кубических текстур до
появления конвейера рисования. Эта часть R14 предоставляет закрытые типы
`TextureBase`, `Texture` и `CubeTexture` в `flash.display3D.textures`.
TextureBase — базовый диспетчер событий; прямое создание не допускается.
Живой Context3D владеет общим графическим устройством; нативная запись
владения удерживает текстуры независимо от порядка сборки GC. Нет второй
реализации для JIT и указателя на гостя в машинном коде. Текстура является
хранилищем RGBA8, доступным шейдеру; только обычная текстура может быть целью рисования.

Текстура занимает одну запись и делит бюджет устройства (32 МиБ логических
байтов, 256 записей, включая поверхности и геометрию). Точный размер
mip-цепочки проверяется [fvm_graphics_texture_layout](FVM_GRAPHICS_TEXTURE_LAYOUT.ru.md)
до выделения и учитывается в бюджете работы текущего вызова. Стороны уровня
уменьшаются вдвое независимо до единицы; всё хранилище изначально нулевое.
Используются только ресурсы текущего Context3D, даже если новое устройство
повторно использует то же числовое значение токена.

## Справочник

Классам и методам необходимы как минимум SWF 13 и FP11.0. Допуск синхронный в потоке владельца.
Поддерживаются только перечисленные сигнатуры базового профиля.

[Границы допуска форматов](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md): COMPRESSED_ALPHA только при SWF17/FP11.4, включая createCubeTexture.

| Метод | Параметры и поведение |
| --- | --- |
| `Context3D.createTexture(width:int, height:int, format:String, optimizeForRenderToTexture:Boolean):Texture` | Ширина и высота в пикселях — степени двойки от 1 до 2048 (RGBA8 до 4096 при [явном CPU baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md)). `Context3DTextureFormat.BGRA` ("bgra") и любой optimizeForRenderToTexture либо COMPRESSED ("compressed") с false (логический DXT1). Выделяет полную mip-цепочку. |
| `Context3D.createCubeTexture(size:int, format:String, optimizeForRenderToTexture:Boolean):CubeTexture` | Те же правила, шесть квадратных граней size × size. |
| `Texture.uploadFromBitmapData(source:BitmapData, miplevel:uint=0):void` | Живой источник точно размеров выбранного уровня. Берёт изменяемые straight RGBA8-байты bitmap. |
| `Texture.uploadFromByteArray(data:ByteArray, byteArrayOffset:uint, miplevel:uint=0):void` | Абсолютное байтовое смещение; копирование полного уровня из плотных BGRA-байтов. |
| `CubeTexture.uploadFromBitmapData(source:BitmapData, side:uint, miplevel:uint=0):void` | То же правило bitmap; side выбирает грань 0..5. |
| `CubeTexture.uploadFromByteArray(data:ByteArray, byteArrayOffset:uint, side:uint, miplevel:uint=0):void` | То же правило байтов, явная грань. |
| `Texture/CubeTexture.uploadCompressedTextureFromByteArray(data:ByteArray, byteArrayOffset:uint, async:Boolean=false):void` | [Старый raw ATF 3 (DXT1/ETC1/PVRTC1)](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md); синхронно или ограниченно асинхронно, целая цепочка; textureReady после публикации владельцем. |
| `TextureBase.dispose():void` | Немедленно освобождает хранилище; повторный вызов, в том числе после удаления контекста, безопасен. Недостижимые обёртки удаляет GC. |

Уровень mip по умолчанию — 0. Номера граней 0..5 соответствуют обычному
порядку +X, −X, +Y, −Y, +Z, −Z; [ориентация эталонной выборки](GRAPHICS_SAMPLER.ru.md) реализована и проверена. В ByteArray четыре байта на пиксель B,G,R,A, строки плотные.
Адаптер меняет R и B для нативного RGBA8 без преобразования alpha. Endian
и position не влияют на операцию и не изменяются. BitmapData используется
в изменяемом состоянии, а не как снимок вывода при lock. Объект-источник
и указатель на него не удерживаются. Другие mip-уровни не генерируются.

Неверный размер, mip, грань, короткий диапазон байтов или несовпадающий размер
bitmap вызывают RangeError. Неверный/null источник — TypeError; удалённый
BitmapData, неподдерживаемый формат — ArgumentError.
Загрузка в удалённую текстуру или контекст вызывает Error. При отказе прежние
байты сохраняются. Исчерпание памяти устройства или бюджета работы может
явно остановить операцию VM. `COMPRESSED` поддерживает синхронный и ограниченный асинхронный raw ATF 3 (DXT1/ETC1/PVRTC1); обычный upload пикселей и RTT запрещены. Начиная с SWF17/FP11.4 доступен [COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md) с raw ATF 5 (DXT5/двойной ETC1/PVRTC1 RGBA). С FP11.3 доступен [Постепенная загрузка mip](AVM2_STAGE3D_STREAMING.ru.md). [ATF v2 для SWF21+](AVM2_STAGE3D_ATF_V2.ru.md) поддержан в 0.2773 для 2D. Нет гостевого ATF v3, неявного изменения размера, гарантии
совместимости premultiplied-alpha и физического GPU. [setTextureAt и AGAL tex](AVM2_CONTEXT3D_SET_TEXTURE_AT.ru.md) выполняют выборку RGBA8 на CPU. [Цели рисования](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) выводят в mip 0.

## Пример

```actionscript
var t:Texture = ctx.createTexture(2, 2, Context3DTextureFormat.BGRA, false);
var b:BitmapData = new BitmapData(2, 2, true, 0xff123456);
t.uploadFromBitmapData(b); // mip 0 — 16 байтов
var bytes:ByteArray = new ByteArray();
bytes.writeByte(3);
bytes.writeByte(2);
bytes.writeByte(1);
bytes.writeByte(4);
t.uploadFromByteArray(bytes, 0, 1); // mip 1 — RGBA(1,2,3,4)
b.dispose();
t.dispose();
```

[Полный пример SWF](../examples/actionscript/swf13_stage3d/Stage3DMovie.as)
и [раннер C++98](../tests/avm2_stage3d.cpp) проверяют точные байты провайдера,
нулевые нетронутые уровни, наследование, откат при отказе, удаление и повторное
создание контекста в обоих движках. Требуются реальные нативные входы JIT без
fallback. [Реализация](../src/avm2/stage3d_textures.cpp) использует
[нативную загрузку текстур](FVM_GRAPHICS_TEXTURE_UPLOAD.ru.md).

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md) — явное включение, RGBA8 2D/NPOT до 4096, 13 mip; cube/ATF и GPU не расширены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:159](../include/flashvm/graphics_texture.h#L159) |
<!-- source-links:end -->
