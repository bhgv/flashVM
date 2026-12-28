# Эталонная поверхность D24S8 (R16)

[English](GRAPHICS_DEPTH.md) · [Рисование](GRAPHICS_DRAW.ru.md) ·
[API глубины AS3](AVM2_CONTEXT3D_DEPTH.ru.md) · [Туториал C90](../examples/embedding/graphics_depth/README.ru.md)

Необязательная общая back-поверхность хранит D24 unorm в трёх little-endian
байтах и одном S8 на пиксель. Она входит в постоянный бюджет устройства
вместе с двумя RGBA8 и буферами. При настройке глубина равна 1, stencil 0.
Прежний configure освобождает D24S8; потеря контекста освобождает её вместе
с ресурсами. Выделение и принятие провайдером транзакционны, включая размеры
и бюджет.

Depth test сравнивает квантованное входное значение и сохранённое одним из
восьми селекторов. Входное z/w аффинно в экранных барицентриках, в отличие
от varying шейдера. Эталонное правило округляет к ближайшей 24-битной пробе
с ограничением границ. Depth write включается независимо; discard не меняет
глубину. Рабочие изображения цвета и глубины публикуются только при успехе
всего индексированного пакета. Stencil сохраняется, независимо очищается и применяется [эталонным stencil pipeline](GRAPHICS_STENCIL.ru.md); исходные операции его сохраняют.

## API

- [fvm_graphics_device_configure_reference_depth](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_DEPTH.ru.md)
- [fvm_graphics_device_has_reference_depth](FVM_GRAPHICS_DEVICE_HAS_REFERENCE_DEPTH.ru.md)
- [fvm_graphics_device_clear_reference](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.ru.md)
- [fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.ru.md)
- [fvm_graphics_device_set_depth_state](FVM_GRAPHICS_DEVICE_SET_DEPTH_STATE.ru.md)

ABI провайдера эталонной поверхности не меняется; общей D24S8 владеет
устройство, старые провайдеры могут отклонить неподдерживаемое состояние.
Scratch добавляет максимум по одной копии RGBA8 и D24S8. В metered draw
учитываются обе. Пока без GPU depth/stencil, MSAA, render targets,
физического устройства и независимого сравнения растера Adobe.
[Нативная регрессия depth](../tests/graphics_depth.c).

При выбранной области текстуры операции используют её активную грань и отдельную временную D24S8; иначе back. [Эталонная цель](GRAPHICS_RENDER_TARGET.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `fvm_graphics_device_configure_reference_depth` | function | [include/flashvm/graphics_depth.h:27](../include/flashvm/graphics_depth.h#L27) |
| `fvm_graphics_device_has_reference_depth` | function | [include/flashvm/graphics_depth.h:33](../include/flashvm/graphics_depth.h#L33) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_set_depth_state` | function | [include/flashvm/graphics_depth.h:61](../include/flashvm/graphics_depth.h#L61) |
<!-- source-links:end -->
