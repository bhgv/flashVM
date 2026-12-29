# fvm_graphics_texture_sample_cube

[English](FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.md) · [RGBA8](GRAPHICS_SAMPLER.ru.md) · [C89](../examples/embedding/graphics_textures/README.ru.md)

```c
#include "flashvm/graphics_sampler.h"
FVM_Result fvm_graphics_texture_sample_cube(FVM_GraphicsDevice *device, FVM_GraphicsHandle texture, double x, double y, double z, double lod, const FVM_GraphicsSamplerState *sampler, float out[FVM_GRAPHICS_SAMPLE_COMPONENTS]);
```

Выбирает отсчёт живого шестигранного куба по конечному ненулевому направлению XYZ; оба адресных селектора CLAMP. Проекция, явный LOD и поведение края определены общим договором. Выход — доступный на запись массив четырёх float. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает RGBA; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный ввод, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) либо ошибка провайдера возвращается без изменения выхода. Только поток владельца, синхронно, без выделения и межгранной фильтрации.

С 0.2822 та же функция допускает нативный RGBA16F, возвращая конечные значения без clamp: до восьми чтений по 8 байт, без нормировки байтов. [Договор](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_SAMPLE_COMPONENTS` | macro / define | [include/flashvm/graphics_sampler.h:14](../include/flashvm/graphics_sampler.h#L14) |
| `fvm_graphics_texture_sample_cube` | function | [include/flashvm/graphics_sampler.h:99](../include/flashvm/graphics_sampler.h#L99) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
