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

<a id="rgba16f-storage-02822"></a>
## RGBA16F (0.2822)

Создать [fvm_graphics_texture_create_encoded](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.ru.md)
с [FVM_GRAPHICS_TEXTURE_RGBA16F](../include/flashvm/graphics_texture.h#L65) на встроенном CPU без constrained.
[Разметка](FVM_GRAPHICS_TEXTURE_LAYOUT_HALF.ru.md),
[загрузка](FVM_GRAPHICS_TEXTURE_UPLOAD_HALF.ru.md) и
[чтение](FVM_GRAPHICS_TEXTURE_READ_HALF.ru.md) точных конечных слов
binary16 RGBA, little-endian, 8 байт на тексель. Общие info/level выдают
физический размер; старые байтовые upload/read и ATF отклоняют half.
Стороны POT до 2048, 1 или 6 граней, полная цепочка в прежнем бюджете.
С 0.2823 [нативная MRT-транзакция](GRAPHICS_AGAL2.ru.md#rgba16f-mrt-02823) записывает конечные half-уровни со [смешиванием с 0.2825](GRAPHICS_AGAL2.ru.md#half-blend-02825); для выбранной грани см. [RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826).
[Выборка AGAL2](GRAPHICS_AGAL2.ru.md#rgba16f-storage-02822) ·
[Исполняемый тест](../tests/graphics_texture_half.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:77](../include/flashvm/graphics_texture.h#L77) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:151](../include/flashvm/graphics_texture.h#L151) |
| `fvm_graphics_texture_encoding` | function | [include/flashvm/graphics_texture.h:103](../include/flashvm/graphics_texture.h#L103) |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:111](../include/flashvm/graphics_texture.h#L111) |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:159](../include/flashvm/graphics_texture.h#L159) |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:119](../include/flashvm/graphics_texture.h#L119) |
| `FVM_GRAPHICS_TEXTURE_RGBA16F` | enum constant | [include/flashvm/graphics_texture.h:65](../include/flashvm/graphics_texture.h#L65) |
| `fvm_graphics_texture_upload` | function | [include/flashvm/graphics_texture.h:133](../include/flashvm/graphics_texture.h#L133) |
<!-- source-links:end -->
