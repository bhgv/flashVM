# fvm_graphics_device_configure

[English](FVM_GRAPHICS_DEVICE_CONFIGURE.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Атомарно заменить back- и front-изображения.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_configure(FVM_GraphicsDevice *device, unsigned int width, unsigned int height);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: активное устройство. width/height: положительные пиксели, не более 4096 по каждой стороне. Каждое изображение — плотный RGBA8; 8*width*height логических байт на пару. Буферы остаются живы.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

FVM_OK; FVM_INVALID_ARGUMENT при неверном размере/null; FVM_ERROR при потере; FVM_OUT_OF_MEMORY сверх бюджета; отказ провайдера сохраняет прежнее состояние.

[Объявление](../include/flashvm/graphics_device.h#L128).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_configure` | function | [include/flashvm/graphics_device.h:128](../include/flashvm/graphics_device.h#L128) |
<!-- source-links:end -->
