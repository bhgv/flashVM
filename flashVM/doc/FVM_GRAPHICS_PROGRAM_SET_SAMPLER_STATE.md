# fvm_graphics_program_set_sampler_state

[Русский](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.ru.md) · [Sampler bank](GRAPHICS_PROGRAM_SAMPLER_STATE.md)

```c
FVM_Result fvm_graphics_program_set_sampler_state(FVM_GraphicsDevice *device,
    unsigned int slot, const FVM_GraphicsSamplerState *state);
```

Device and pointer required. Slot 0..7, exact struct_size; only clamp/repeat on each axis, nearest/linear and three mip modes. Copies state without allocation. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid arguments, [FVM_ERROR](../include/flashvm/flashvm.h#L45) for a lost device, [FVM_OK](../include/flashvm/flashvm.h#L44) on success. Failure does not change bank or output. Owner thread outside callbacks; no GC/provider/GPU work.

[Source / Исходник](../src/capi/graphics_program_sampler.c) · [Test / Тест](../tests/graphics_program_sampler_state.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_set_sampler_state` | function | [include/flashvm/graphics_program.h:108](../include/flashvm/graphics_program.h#L108) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
