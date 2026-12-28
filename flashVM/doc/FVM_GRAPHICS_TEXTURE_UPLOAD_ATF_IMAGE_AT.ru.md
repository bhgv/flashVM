# fvm_graphics_texture_upload_atf_image_at

[English](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.md) · [ATF](GRAPHICS_ATF.ru.md) · [Заголовок](../include/flashvm/graphics_atf.h) · [Реализация](../src/capi/graphics_atf_image_upload.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_texture_upload_atf_image_at(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int first_level,
    const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes);
```

Нативный C API FlashVM публикует отдельно декодированное изображение в непрерывный диапазон mip (например, самостоятельный ATF 2×2 в mip 1 текстуры 4×4). Это не интерпретация разреженного ATF и не восстановление отсутствующих исходных байтов.

- `device` — живое устройство, вызов в его потоке-владельце.
- `texture` — живой токен своего устройства; число граней и логическая кодировка должны совпадать (RGBA принимает оба raw-тега, DXT1 требует 3, DXT5 — 5).
- `first_level` — индекс первого mip назначения с нуля; его ширина/высота равны базе изображения, вся цепочка помещается в оставшиеся уровни. У куба один диапазон для шести граней.
- `image` — заимствованное живое неизменяемое изображение, пригодное для повторного использования после любого статуса. Вызывающий исключает параллельное удаление.
- `max_scratch_bytes` — предел байт одной полной временной копии цели; ноль достаточен только при полном покрытии. Для частичного диапазона нужен callback чтения провайдера. Стек, заимствованное изображение и удерживаемая текстура не входят в лимит.

OK — одна успешная атомарная публикация; INVALID_ARGUMENT — отсутствующий/несовместимый/потерянный/чужой/удалённый токен либо неверный диапазон; OUT_OF_MEMORY — недостаточный лимит или отказ выделения; UNSUPPORTED — частичный диапазон без чтения. Ошибки callback передаются без замены. По контракту атомарной записи провайдера при ошибке цель неизменна. Остальные mip сохраняются на момент публикации. Успех с заменой mip 0 помечает связанную MSAA-цель dirty; загрузка младших уровней сохраняет пробы mip 0. Синхронно, без нового токена или передачи владения.

```c
/* image — декодированный ATF 2x2 с одним mip, цель — RGBA 4x4
 * с тремя уровнями (84 байта). */
FVM_Result result = fvm_graphics_texture_upload_atf_image_at(
    device, texture, 1, image, 84);
```

Прежний [upload префикса](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md) равносилен вызову с нулём. См. [decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md), [освобождение](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md), [тест диапазонов куба](../tests/graphics_atf_image_fixture.inc), [отказы провайдера](../tests/graphics_atf_image_provider_fixture.inc) и [MSAA](../tests/graphics_multisample.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload_atf_image_at` | function | [include/flashvm/graphics_atf.h:152](../include/flashvm/graphics_atf.h#L152) |
| `FVM_GraphicsAtfImage` | struct | [src/capi/graphics_atf_image_private.h:12](../src/capi/graphics_atf_image_private.h#L12) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
