# fvm_graphics_device_set_render_back

[English](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.md) · [Обзор](GRAPHICS_RENDER_TARGET.ru.md) · [Туториал](../examples/embedding/graphics_draw/README.ru.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_set_render_back(FVM_GraphicsDevice *device);
```

Библиотека flashvm. Заимствует настроенное активное устройство в потоке
владельца. Завершает область текстуры, освобождает временную D24S8 и пробы цвета и
возвращает pipeline/stencil backbuffer. Цвет уже находится в текстуре.
Без present, копирования цвета, callback провайдера, погашения токена
текстуры или передачи владения. Повторный вызов для backbuffer допустим.

[FVM_OK](../include/flashvm/flashvm.h#L44) при успехе,
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null,
[FVM_ERROR](../include/flashvm/flashvm.h#L45) для потерянного/ненастроенного устройства.
[Выбрать текстуру](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.ru.md) для входа в область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_set_render_back` | function | [include/flashvm/graphics_target.h:45](../include/flashvm/graphics_target.h#L45) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
