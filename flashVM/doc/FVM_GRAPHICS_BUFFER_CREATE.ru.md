# fvm_graphics_buffer_create

[English](FVM_GRAPHICS_BUFFER_CREATE.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Создать нулевой нативный буфер с непереиспользуемым токеном.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_buffer_create(FVM_GraphicsDevice *device, size_t bytes, FVM_GraphicsHandle *out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: активное устройство, поверхность не нужна. bytes: положительная длина в оставшемся бюджете. out: записываемый токен, неизменен при ошибке. Дескриптор провайдера не выдаётся.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

FVM_OK; FVM_INVALID_ARGUMENT для null/нуля; FVM_ERROR при потере/нарушении контракта; FVM_OUT_OF_MEMORY при нехватке бюджета/слотов/памяти; FVM_UNSUPPORTED при исчерпании токенов; статус провайдера.

[Объявление](../include/flashvm/graphics_device.h#L149).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_create` | function | [include/flashvm/graphics_device.h:149](../include/flashvm/graphics_device.h#L149) |
<!-- source-links:end -->
