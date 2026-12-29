# fvm_graphics_program_set_sampler_state2

[English](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_program_sampler.c)

## Синтаксис

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_set_sampler_state2(FVM_GraphicsDevice *device,
    unsigned int slot, const FVM_GraphicsSamplerState *state);
```

Копировать эффективное состояние в нативный банк устройства. Обычная привязка или успешная перезагрузка привязанной программы заменяет используемые состояния кроме ignoresampler. Ошибка не меняет банк.

- `device`: живое графическое устройство-владелец.
- `slot`: номер fs от нуля (0..15; старый 0..7).
- `state`: заимствованная запись [FVM_GraphicsSamplerState](../include/flashvm/graphics_sampler.h#L60) точного размера; clamp/repeat по осям, nearest/linear и mip none/nearest/linear.

[FVM_OK](../include/flashvm/flashvm.h#L44) копирует состояние; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверные входы, [FVM_ERROR](../include/flashvm/flashvm.h#L45) — потеря, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — высокий constrained. При отказе состояние неизменно. Ограничения конкретной текстуры проверяются preflight.

С 0.2806. Библиотека FlashVM; синхронный вызов C89/C++98 в потоке владельца, без повторного входа и удержания указателей. Не объявляет Standard AS3 и не гарантирует возможности GPU.

## Пример

```c
/* Входы и выходы уже корректно инициализированы. */
if (fvm_graphics_program_set_sampler_state2(device, 15, &state) != FVM_OK)
{
    /* Обработать ошибку. */
}
```

[Прежний API](FVM_GRAPHICS_PROGRAM_SET_SAMPLER_STATE.ru.md) ·
[Исполняемый тест](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_set_sampler_state2` | function | [include/flashvm/graphics_program2.h:141](../include/flashvm/graphics_program2.h#L141) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
