# Хранилище проб CPU и resolve

[English](README.md) · [Исходник C90](main.c) · [Концепция multisampling](../../../doc/GRAPHICS_MULTISAMPLE.ru.md)

Из каталога настроенной сборки FlashVM (см. [настройку C90 draw](../graphics_draw/README.ru.md)):

```sh
cmake --build . --target flashvm_examples_embedding_graphics_multisample_main
./flashvm_examples_embedding_graphics_multisample_main
```

Пример владеет CPU-устройством, настраивает один пиксель backbuffer с четырьмя
пробами и D24S8, очищает каждую пробу до одинакового цвета/depth/stencil,
запрашивает число проб активной цели, читает упакованную поверхность проб
и показывает обычный разрешённый пиксель RGBA8. Устройство освобождается
даже при отказе последующей операции.

- [Настройка](../../../doc/FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.ru.md) и [запрос проб](../../../doc/FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.ru.md).
- [Очистка](../../../doc/FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.ru.md), [чтение depth](../../../doc/FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.ru.md) и [present](../../../doc/FVM_GRAPHICS_DEVICE_PRESENT.ru.md).

Первая строка: `4x resolved RGBA: 32 64 96 255`. Каждая проба выводит
`0 0 128 23` (D24 little-endian и S8). [Отдельная нативная регрессия](../../../tests/graphics_multisample.c)
рисует дополняющие треугольники, проверяет дробное покрытие края, независимые
depth/stencil, откат, изоляцию текстурной цели и потерю контекста.

Последний шаг выбирает независимую текстуру 1x1 с 8x пробами цвета через [fvm_graphics_device_set_render_texture_multisample](../../../doc/FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.ru.md), очищает, читает обычную RGBA8 и возвращается к прежней backbuffer 4x. Последняя строка: `8x texture RGBA: 32 64 96 255`.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_render_texture_multisample` | function | [include/flashvm/graphics_multisample.h:50](../../../include/flashvm/graphics_multisample.h#L50) |
<!-- source-links:end -->
