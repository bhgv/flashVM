# fvm_graphics_program_sampler2

[English](FVM_GRAPHICS_PROGRAM_SAMPLER2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_program_sampler.c)

## Синтаксис

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_sampler2(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot, unsigned int *out_faces,
    FVM_GraphicsSamplerState *out);
```

Копировать объявленное состояние fs загруженного фрагментного плана, не изменяемый банк устройства. Доступный диапазон задаёт версия фрагмента.

- `device`: живое графическое устройство-владелец.
- `slot`: номер fs от нуля (0..15; старый 0..7).
- `handle`: живая готовая программа устройства.
- `out_faces`: записываемое число граней (1 для 2D, 6 для cube).
- `out`: записываемая запись семплера с точным struct_size.

[FVM_OK](../include/flashvm/flashvm.h#L44) копирует оба результата. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — неиспользуемый допустимый слот, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный handle/диапазон/указатели/размер (AGAL1 отклоняет 8..15), [FVM_ERROR](../include/flashvm/flashvm.h#L45) — неготовая программа. При отказе оба выхода неизменны.

С 0.2806. Библиотека FlashVM; синхронный вызов C89/C++98 в потоке владельца, без повторного входа и удержания указателей. Не объявляет Standard AS3 и не гарантирует возможности GPU.

## Пример

```c
/* Входы и выходы уже корректно инициализированы. */
if (fvm_graphics_program_sampler2(device, program, 15, &faces, &state) != FVM_OK)
{
    /* Обработать ошибку. */
}
```

[Прежний API](FVM_GRAPHICS_PROGRAM_SAMPLER.ru.md) ·
[Исполняемый тест](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_sampler2` | function | [include/flashvm/graphics_program2.h:124](../include/flashvm/graphics_program2.h#L124) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
