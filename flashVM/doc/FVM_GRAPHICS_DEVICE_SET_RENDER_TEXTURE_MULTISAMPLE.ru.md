# fvm_graphics_device_set_render_texture_multisample

[English](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.md) · [Концепция](GRAPHICS_MULTISAMPLE.ru.md) · [Пример](../examples/embedding/graphics_multisample/README.ru.md)

```c
#include <flashvm/graphics_multisample.h>
FVM_Result fvm_graphics_device_set_render_texture_multisample(
    FVM_GraphicsDevice *device, FVM_GraphicsHandle texture, unsigned int face,
    unsigned int samples, int with_depth);
```

Библиотека flashvm. Синхронный выбор в потоке владельца настроенного устройства.

| Параметр | Значение |
| --- | --- |
| device | Заимствованное живое устройство. |
| texture | Живой RGBA8/RGBA16F-токен своего устройства, слабая ссылка. |
| face | 0 для 2D; 0..5 для cube. Только mip 0. |
| samples | 1, 2, 4, 8; больше 1 требует встроенного CPU-провайдера. |
| with_depth | Строго 0 или 1. Необязательная независимая D24S8 на пробу. |

Для грани P пикселей и N проб дополнительные цвета занимают 4PN (RGBA8) / 8PN (RGBA16F) байт при
N > 1, плюс 4PN для запрошенной depth/stencil, в лимите устройства.
Выделенная разрешённая текстура не дублируется постоянной однопробной
поверхностью. При проверке бюджета вычитается память прежней области.
Новая область начинается из разрешённой текстуры с depth 1 и stencil 0,
наследованным pipeline вне viewport, полным viewport и отключённым scissor.
Пробы лениво разворачиваются из разрешённой грани при первом draw либо
после clear/upload в эту грань. Успешный draw сразу делает resolve,
сохраняет пробы до конца области; чтение текстуры — RGBA8/RGBA16F.
Другие грани/mip и backbuffer независимы.

OK — выбор успешен. INVALID_ARGUMENT — неверное число, флаг, токен или
грань. ERROR — потеря/нет настройки; UNSUPPORTED — нет обязательного
эталонного callback или не-CPU multisampling; OUT_OF_MEMORY — отказ бюджета
или выделения. При отказе прежняя область цела. Без гостевого reentry и
блокирующего I/O. Завершить область через
[fvm_graphics_device_set_render_back](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.ru.md)
или успешные present/resize/dispose/loss. Новый выбор создаёт новые пробы,
не сохраняет depth между областями. Без GPU MSAA, неявной генерации mip
или заявления о совпадении пикселей Adobe.

Одна проба соответствует старому [fvm_graphics_device_set_render_texture](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.ru.md).
Запросить [fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.ru.md)
до чтения D24S8. Реализация: [graphics_target.c](../src/capi/graphics_target.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — только CPU. Текстура сохраняет собственный физический формат.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:59](../include/flashvm/graphics_multisample.h#L59) |
| `fvm_graphics_device_set_render_back` | function | [include/flashvm/graphics_target.h:45](../include/flashvm/graphics_target.h#L45) |
| `fvm_graphics_device_set_render_texture` | function | [include/flashvm/graphics_target.h:35](../include/flashvm/graphics_target.h#L35) |
| `fvm_graphics_device_set_render_texture_multisample` | function | [include/flashvm/graphics_multisample.h:50](../include/flashvm/graphics_multisample.h#L50) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
