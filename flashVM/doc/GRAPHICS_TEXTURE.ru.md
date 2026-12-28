# Хранилище текстур RGBA8 (staging)

[English](GRAPHICS_TEXTURE.md) · [ABI устройства](GRAPHICS_DEVICE.ru.md) · [Пример](../examples/embedding/graphics_textures/README.ru.md)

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
гостевой адаптер использует эти номера; ориентация выборки ещё не реализована. Нет неявной генерации mip,
преобразования формата/альфы или распаковки ATF.

Владелец вызывает create, info/level, upload, dispose. Токен текстуры
недопустим для обычных buffer info/upload/dispose и прежнего пакета upload;
текстурный API также отклоняет обычные, чужие, удалённые и потерянные
токены. Потеря/удаление устройства освобождает текстуры и геометрию.

- [fvm_graphics_texture_layout](FVM_GRAPHICS_TEXTURE_LAYOUT.ru.md)
- [fvm_graphics_texture_create](FVM_GRAPHICS_TEXTURE_CREATE.ru.md)
- [fvm_graphics_texture_info](FVM_GRAPHICS_TEXTURE_INFO.ru.md)
- [fvm_graphics_texture_level](FVM_GRAPHICS_TEXTURE_LEVEL.ru.md)
- [fvm_graphics_texture_upload](FVM_GRAPHICS_TEXTURE_UPLOAD.ru.md)
- [fvm_graphics_texture_dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md)
- [fvm_graphics_texture_sample](FVM_GRAPHICS_TEXTURE_SAMPLE.ru.md)

Независимый [тест C90](../tests/graphics_texture_fixture.inc) проверяет
прямоугольную цепочку 4x2, все шесть граней cube 2x2, точные байты и откат,
общий бюджет, старые и чужие токены, отказ пакета и внедрённый отказ
независимого mock. [Гостевые текстуры AS3](AVM2_STAGE3D_TEXTURES.ru.md) используют это хранилище.
Доступны [явная выборка RGBA8](FVM_GRAPHICS_TEXTURE_SAMPLE.ru.md) и [привязки AGAL1](GRAPHICS_TEX_PROGRAM.ru.md). Сжатые форматы, направление cube/LOD и настоящие GPU-текстуры остаются открытыми.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:90](../include/flashvm/graphics_texture.h#L90) |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:62](../include/flashvm/graphics_texture.h#L62) |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:118](../include/flashvm/graphics_texture.h#L118) |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:70](../include/flashvm/graphics_texture.h#L70) |
| `fvm_graphics_texture_sample` | function | [include/flashvm/graphics_sampler.h:47](../include/flashvm/graphics_sampler.h#L47) |
| `fvm_graphics_texture_upload` | function | [include/flashvm/graphics_texture.h:82](../include/flashvm/graphics_texture.h#L82) |
<!-- source-links:end -->
