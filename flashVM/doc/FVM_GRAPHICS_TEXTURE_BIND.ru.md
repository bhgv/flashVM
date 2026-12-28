# fvm_graphics_texture_bind

[English](FVM_GRAPHICS_TEXTURE_BIND.md) · [Слоты текстур](GRAPHICS_TEX_PROGRAM.ru.md) · [Чтение привязки](FVM_GRAPHICS_TEXTURE_GET_BINDING.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_bind(FVM_GraphicsDevice *device,
    unsigned int slot, FVM_GraphicsHandle texture);
```

Линковать библиотеку FlashVM. Выбирает живую 2D/cube-текстуру для одного
регистра фрагмента без рисования и загрузки.

| Параметр | Значение |
| --- | --- |
| device | Существующее устройство потока владельца, заимствовано. |
| slot | Слот сэмплера фрагмента от нуля, 0..7. |
| texture | Живой токен текстуры своего устройства либо нулевые owner и token для отвязки. |

[FVM_OK](../include/flashvm/flashvm.h#L44) изменяет только выбранный слот. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет
null устройства, неверный слот, не текстуру, чужой или старый токен.
[FVM_ERROR](../include/flashvm/flashvm.h#L45) означает потерянное устройство. При любом отказе слот неизменен.
Без выделения, callback; синхронно, только поток владельца. Слот слабый;
dispose и потеря контекста очищают все совпадающие слоты. Привязка не
удерживает хранилище устройства и не меняет его размер.

## Пример

```c
FVM_GraphicsHandle none = {0, 0};
if (fvm_graphics_texture_bind(device, 7, texture) == FVM_OK)
{
    /* Выполнить связанный фрагментный план с fs7. */
    fvm_graphics_texture_bind(device, 7, none);
}
```

См. [полную регрессию C90](../tests/graphics_tex_program.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_texture.h:100](../include/flashvm/graphics_texture.h#L100) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
