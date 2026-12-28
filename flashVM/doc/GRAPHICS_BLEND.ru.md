# Явные факторы эталонного смешивания (R16)

[English](GRAPHICS_BLEND.md) · [Индексированное рисование](GRAPHICS_DRAW.ru.md) ·
[AS3](AVM2_CONTEXT3D_BLEND.ru.md) · [Туториал C90](../examples/embedding/graphics_draw/README.ru.md)

Эталонное draw-устройство принимает отдельные множители источника и назначения.
Все четыре компоненты источника ограничиваются [0,1], RGBA8 назначения
нормализуется в [0,1]. Каждый множитель вычисляется из исходного снимка
источника/назначения, до изменения компонент. Аддитивное уравнение для
компоненты: `clamp(source * sourceFactor + destination * destinationFactor)`;
округление к ближайшему RGBA8 по существующему эталонному правилу.
Маска цвета действует после смешивания, discard/отказ depth/stencil запрещает
запись цвета. Явная формула отличается от прежнего нормированного straight-alpha
source-over: красный с альфой 0.5 поверх непрозрачного синего с sourceAlpha
и oneMinusSourceAlpha даёт RGBA (128,0,128,191), а не альфу 255.

Факторы: ZERO, ONE, SOURCE_COLOR, ONE_MINUS_SOURCE_COLOR, SOURCE_ALPHA,
ONE_MINUS_SOURCE_ALPHA, DESTINATION_COLOR, ONE_MINUS_DESTINATION_COLOR,
DESTINATION_ALPHA, ONE_MINUS_DESTINATION_ALPHA. Цветовые используют текущую
компоненту, альфа использует исходную альфу для всех компонент.
Прежнее поле blend pipeline не меняется. Явное состояние читается отдельным
getter. Configure/loss или успешная явная замена всего set_pipeline
отключает режим факторов (ONE/ZERO по умолчанию); отдельные изменения
маски, глубины, culling и scissor сохраняют его. ABI v1 провайдера не меняется.
Необязательному эталонному состоянию нужны callback read/replace backbuffer;
автоматического GPU fallback или отправки факторов провайдеру нет.

- [fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md)
- [fvm_graphics_device_get_blend_factors](FVM_GRAPHICS_DEVICE_GET_BLEND_FACTORS.ru.md)

[Нативные тесты точных байтов](../tests/graphics_draw.c). Физический GPU, MSAA,
независимая сверка Adobe и форматы render targets остаются открытыми.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_blend_factors` | function | [include/flashvm/graphics_blend.h:58](../include/flashvm/graphics_blend.h#L58) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_blend.h:49](../include/flashvm/graphics_blend.h#L49) |
<!-- source-links:end -->
