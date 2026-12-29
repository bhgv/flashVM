# fvm_graphics_program_set_sampler_state

[English](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.md) · [Sampler bank](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md)

```c
FVM_Result fvm_graphics_program_set_sampler_state(FVM_GraphicsDevice *device,
    unsigned int slot, const FVM_GraphicsSamplerState *state);
```

Устройство и указатель обязательны. Слот 0..7, точный struct_size; принимаются только clamp/repeat отдельно на обеих осях, nearest/linear и три mip-режима. Копирует состояние без выделения. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном аргументе, [FVM_ERROR](../include/flashvm/flashvm.h#L45) для потерянного устройства, [FVM_OK](../include/flashvm/flashvm.h#L44) при успехе. Ошибка не меняет банк или выход. Поток владельца вне callback, без GC/provider и GPU.

[Source / Исходник](../src/capi/graphics_program_sampler.c) · [Test / Тест](../tests/graphics_program_sampler_state.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_set_sampler_state` | function | [include/flashvm/graphics_program.h:106](../include/flashvm/graphics_program.h#L106) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
