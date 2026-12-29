# fvm_graphics_program_sampler

[English](FVM_GRAPHICS_PROGRAM_SAMPLER.md) · [AGAL tex](GRAPHICS_AGAL_TEXTURE.ru.md) · [Example](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```c
#include "flashvm/graphics_program.h"
FVM_Result fvm_graphics_program_sampler(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces, FVM_GraphicsSamplerState *out);
```

Копирует неизменные метаданные сэмплера загруженной своей программы, слот 0..7. Оба выхода доступны на запись и не пересекаются; out->struct_size точного размера. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает число граней (1 или 6), address/filter/mip. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) если слот не используется; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный токен/слот/указатели/размер; [FVM_ERROR](../include/flashvm/flashvm.h#L45) пустая программа. Оба выхода при ошибке неизменны. Bias относится к команде. Без выделения, callback, изменения привязки и GPU. Только поток владельца; независимо от живой текстуры.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.ru.md) — SWF24/FP13, независимые оси, 2D; динамический setSamplerStateAt и GPU остаются открыты.

**0.2780:** [Нативное состояние fs](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md) — bank, ignoresampler, общий preflight и расчёт работы; AS3 допуск ещё открыт.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:212](../include/flashvm/graphics_program.h#L212) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
