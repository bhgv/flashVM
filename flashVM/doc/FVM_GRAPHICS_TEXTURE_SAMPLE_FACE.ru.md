# fvm_graphics_texture_sample_face

[English](FVM_GRAPHICS_TEXTURE_SAMPLE_FACE.md) · [RGBA8](GRAPHICS_SAMPLER.ru.md) · [C89](../examples/embedding/graphics_textures/README.ru.md)

```c
#include "flashvm/graphics_sampler.h"
FVM_Result fvm_graphics_texture_sample_face(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture, unsigned int face, double u, double v, double lod, const FVM_GraphicsSamplerState *sampler, float out[FVM_GRAPHICS_SAMPLE_COMPONENTS]);
```

Выбирает грань живой текстуры от нуля по конечным нормированным U,V и явному конечному LOD. Грань 0 для 2D, 0..5 для куба. Вызывающий передаёт инициализированный сэмплер и доступный на запись массив из четырёх float. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает нормированный RGBA. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный или старый ввод; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — нет чтения буфера. Ошибки провайдера передаются, выход неизменен. Только поток владельца; синхронно, без выделения.

С 0.2822 та же функция допускает нативный RGBA16F, возвращая конечные значения без clamp: до восьми чтений по 8 байт, без нормировки байтов. [Договор](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_SAMPLE_COMPONENTS` | macro / define | [include/flashvm/graphics_sampler.h:14](../include/flashvm/graphics_sampler.h#L14) |
| `fvm_graphics_texture_sample_face` | function | [include/flashvm/graphics_sampler.h:87](../include/flashvm/graphics_sampler.h#L87) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
