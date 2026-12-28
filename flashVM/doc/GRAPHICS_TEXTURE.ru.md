# Хранилище текстур RGBA8 (staging)

[English](GRAPHICS_TEXTURE.md) · [ABI устройства](GRAPHICS_DEVICE.ru.md) · [Пример](../examples/embedding/graphics_textures/README.ru.md)

[RectangleTexture (NPOT)](AVM2_RECTANGLE_TEXTURE.ru.md) · [Layout](FVM_GRAPHICS_TEXTURE_LAYOUT_RECTANGLE.ru.md).

R14 добавляет настоящее обнулённое плотное хранилище текстур поверх
существующего ABI буферов провайдера. Каждая текстура занимает одну запись;
лимиты объёма и числа записей общие с геометрией и парой поверхностей.
Это переносимое промежуточное хранилище для текстур Stage3D
и загрузки GPU, не текстура видеокарты для выборки в шейдере.
Не требуется изменения ABI провайдера или зависимостей GL/Vulkan.

Стороны 1..2048, степени двойки. 2D — одна грань (допустим прямоугольник),
cube — шесть квадратных граней. Ноль уровней запрашивает полную mip-цепочку
до 1x1, положительное число — её начало. Байты R,G,B,A по одному байту
без выравнивания строк; сначала грани, затем уровни. У прямоугольного mip
обе стороны делятся на два, каждая не меньше единицы. Номера граней 0..5;
гостевой адаптер использует эти номера; [ориентация эталонной выборки](GRAPHICS_SAMPLER.ru.md) определена. Нет неявной генерации mip,
неявного преобразования формата/альфы. Явная [загрузка ATF](GRAPHICS_ATF.ru.md) разворачивает BC1/BC3.

Владелец вызывает create, info/level, upload, dispose. Токен текстуры
недопустим для обычных buffer info/upload/dispose и прежнего пакета upload;
текстурный API также отклоняет обычные, чужие, удалённые и потерянные
токены. Потеря/удаление устройства освобождает текстуры и геометрию.

- [fvm_graphics_texture_layout](FVM_GRAPHICS_TEXTURE_LAYOUT.ru.md)
- [fvm_graphics_texture_create](FVM_GRAPHICS_TEXTURE_CREATE.ru.md)
- [fvm_graphics_texture_create_encoded](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.ru.md)
- [fvm_graphics_texture_encoding](FVM_GRAPHICS_TEXTURE_ENCODING.ru.md)
- [fvm_graphics_texture_info](FVM_GRAPHICS_TEXTURE_INFO.ru.md)
- [fvm_graphics_texture_level](FVM_GRAPHICS_TEXTURE_LEVEL.ru.md)
- [fvm_graphics_texture_upload](FVM_GRAPHICS_TEXTURE_UPLOAD.ru.md)
- [fvm_graphics_texture_dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md)

Независимый [тест C90](../tests/graphics_texture_fixture.inc) проверяет
прямоугольную цепочку 4x2, все шесть граней cube 2x2, точные байты и откат,
общий бюджет, старые и чужие токены, отказ пакета и внедрённый отказ
независимого mock. [Гостевые текстуры AS3](AVM2_STAGE3D_TEXTURES.ru.md) используют это хранилище.
[Нативная эталонная выборка](GRAPHICS_SAMPLER.ru.md) поддерживает нормированный RGBA8, фильтрацию, явный LOD и выбор грани. [AGAL tex](GRAPHICS_AGAL_TEXTURE.ru.md) использует выборку на CPU. Физически сжатое хранилище и настоящие GPU-текстуры открыты.

[Чтение mip](FVM_GRAPHICS_TEXTURE_READ.ru.md) и [вывод в mip](GRAPHICS_RENDER_TEXTURE.ru.md).

Логические DXT1/DXT5 неизменны, используют тот же бюджет RGBA8, допускают только совпадающий ATF и чтение, но не обычный upload/RTT. Аппаратное хранение сжатых блоков открыто.

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md) — явное включение, RGBA8 2D/NPOT до 4096, 13 mip; cube/ATF и GPU не расширены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:74](../include/flashvm/graphics_texture.h#L74) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:148](../include/flashvm/graphics_texture.h#L148) |
| `fvm_graphics_texture_encoding` | function | [include/flashvm/graphics_texture.h:100](../include/flashvm/graphics_texture.h#L100) |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:108](../include/flashvm/graphics_texture.h#L108) |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:156](../include/flashvm/graphics_texture.h#L156) |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:116](../include/flashvm/graphics_texture.h#L116) |
| `fvm_graphics_texture_upload` | function | [include/flashvm/graphics_texture.h:130](../include/flashvm/graphics_texture.h#L130) |
<!-- source-links:end -->
