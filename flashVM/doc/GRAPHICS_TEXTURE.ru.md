# Нативное хранилище текстур R14

[English](GRAPHICS_TEXTURE.md) · [API](GRAPHICS_DEVICE.ru.md) · [Туториал](../examples/embedding/graphics_textures/README.ru.md)

Нативный C ABI хранит плотные RGBA8 данные 2D или куба в общей таблице токенов графического устройства. CPU и независимый mock используют прежний ABI провайдеров; никаких GL-объектов. Каждая грань хранит свои mip от нуля, размеры делятся на два вниз и ограничены единицей. Объём вычисляется заранее, включая все грани и уровни. Токены текстур не принимаются типизированным API геометрии, но доверенный нативный код может пользоваться общим байтовым хранилищем. Число ресурсов в info устройства включает текстуры.

Разметка face-major: сначала все уровни грани 0, затем грани 1 и т.д. Порядок числовых граней ещё не связан с направлением кубического семплера. RGBA8 с прямой альфой, верхняя строка первая; stride источника может включать padding, который удаляется перед одной атомарной загрузкой. Плотная копия принадлежит устройству. Все размеры, переполнения, токены и длины проверяются до callback. Dispose, потеря и удаление устройства освобождают всю цепочку.

## API

- [`fvm_graphics_texture_create`](FVM_GRAPHICS_TEXTURE_CREATE.ru.md)
- [`fvm_graphics_texture_info`](FVM_GRAPHICS_TEXTURE_INFO.ru.md)
- [`fvm_graphics_texture_level`](FVM_GRAPHICS_TEXTURE_LEVEL.ru.md)
- [`fvm_graphics_texture_upload_level`](FVM_GRAPHICS_TEXTURE_UPLOAD_LEVEL.ru.md)
- [`fvm_graphics_texture_dispose`](FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md)

## Границы

Хранилище и загрузка, не GPU-текстура и не семплирование. Автоматическое построение mipmap, TextureBase/Texture/CubeTexture AS3, преобразование BitmapData/BGRA, ATF-компрессия, AGAL, вывод и физические провайдеры остаются открыты. В нативном ABI разрешены NPOT; правила исторических профилей будут действовать на гостевом API.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:63](../include/flashvm/graphics_texture.h#L63) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:102](../include/flashvm/graphics_texture.h#L102) |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:72](../include/flashvm/graphics_texture.h#L72) |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:80](../include/flashvm/graphics_texture.h#L80) |
| `fvm_graphics_texture_upload_level` | function | [include/flashvm/graphics_texture.h:93](../include/flashvm/graphics_texture.h#L93) |
<!-- source-links:end -->
