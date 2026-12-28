# Эталонная проверка stencil (R16)

[English](GRAPHICS_STENCIL.md) · [D24S8](GRAPHICS_DEPTH.ru.md) ·
[Методы AS3](AVM2_CONTEXT3D_STENCIL.ru.md) · [Туториал C90](../examples/embedding/graphics_depth/README.ru.md)

Stencil использует существующую общую back-поверхность D24S8, без отдельного
ABI провайдера и графического ресурса. Лицевые и обратные грани имеют независимые
сравнения и тройки действий. Эталонный лицевой обход — по часовой стрелке в
экранных координатах сверху слева. Исходная классификация грани сохраняется
при нормализации обхода растером. Общий байт reference и отдельные маски
чтения/записи по умолчанию 0, 255, 255. Успешная настройка поверхности
сбрасывает обе грани в ALWAYS/KEEP и отключает stencil до задания правил.

В покрытом пикселе сравниваются (reference & readMask) и (stored & readMask)
одним из восьми существующих селекторов. Отказ stencil имеет приоритет над
отказом глубины; при двух успехах выполняется pass. При включённом stencil
допущенный фрагментный шейдер выполняется до применения действия.
Discard сохраняет обе поверхности, включая пути отказа. Результирующий байт
объединяется с прежним через маску записи; нулевая маска ничего не меняет.
Только прохождение обоих включённых тестов разрешает запись цвета и глубины.
Clear независим от масок pipeline. При отказе пакета цвет, глубина и stencil
откатываются вместе через существующий scratch и учёт работы.

Восемь действий: KEEP, ZERO, SET (reference), INVERT, INCREMENT_SATURATE,
DECREMENT_SATURATE, INCREMENT_WRAP, DECREMENT_WRAP. Насыщение ограничивает
до 0/255, циклическое изменение по модулю 256.

- [fvm_graphics_device_set_stencil_actions](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.ru.md)
- [fvm_graphics_device_set_stencil_reference](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.ru.md)

ABI провайдера v1 не меняется. GPU stencil, MSAA и render targets не реализованы.
Это эталонный договор, не попиксельное сравнение с Adobe.
[Нативная регрессия](../tests/graphics_depth.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:37](../include/flashvm/graphics_stencil.h#L37) |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:47](../include/flashvm/graphics_stencil.h#L47) |
<!-- source-links:end -->
