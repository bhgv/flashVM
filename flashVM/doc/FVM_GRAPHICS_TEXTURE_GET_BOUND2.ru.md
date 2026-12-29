# fvm_graphics_texture_get_bound2

[English](FVM_GRAPHICS_TEXTURE_GET_BOUND2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#samplers-02806) · [Implementation / Реализация](../src/capi/graphics_texture_binding.c)

## Синтаксис

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_texture_get_bound2(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle *out);
```

Копировать текущий слабый токен из полного нативного банка. Удаление текстуры очищает все её слоты; потеря контекста очищает их все.

- `device`: живое графическое устройство-владелец.
- `slot`: номер fs от нуля (0..15; старый 0..7).
- `out`: записываемый указатель на дескриптор; без выделения или удержания.

[FVM_OK](../include/flashvm/flashvm.h#L44) копирует дескриптор; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — слот пуст, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный вход, [FVM_ERROR](../include/flashvm/flashvm.h#L45) — потеря, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — высокий constrained. При любом отказе выход неизменен.

С 0.2806. Библиотека FlashVM; синхронный вызов C89/C++98 в потоке владельца, без повторного входа и удержания указателей. Не объявляет Standard AS3 и не гарантирует возможности GPU.

## Пример

```c
/* Входы и выходы уже корректно инициализированы. */
if (fvm_graphics_texture_get_bound2(device, 15, &texture) != FVM_OK)
{
    /* Обработать ошибку. */
}
```

[Прежний API](FVM_GRAPHICS_TEXTURE_GET_BOUND.ru.md) ·
[Исполняемый тест](../tests/graphics_program_agal2_samplers.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_get_bound2` | function | [include/flashvm/graphics_program2.h:116](../include/flashvm/graphics_program2.h#L116) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
