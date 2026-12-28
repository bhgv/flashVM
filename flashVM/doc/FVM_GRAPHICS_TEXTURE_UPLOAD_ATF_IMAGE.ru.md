# fvm_graphics_texture_upload_atf_image

[English](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md) · [ATF](GRAPHICS_ATF.ru.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image_upload.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_texture_upload_atf_image(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const FVM_GraphicsAtfImage *image, size_t max_scratch_bytes);
```

Вызвать у владельца device с живым токеном своей текстуры и живым заимствованным неизменяемым image. Размеры/грани и логический формат совпадают (RGBA принимает оба тега; DXT1/5 требуют 3/5). Число mip цели не меньше изображения. При равном числе — одна запись провайдера без чтения и scratch; max_scratch_bytes может быть нулём. Иначе владелец читает всю текущую цель, заменяет префикс каждой грани с сохранением текущего хвоста. max_scratch_bytes покрывает полный объём назначения, отсутствие buffer_read — UNSUPPORTED. INVALID_ARGUMENT при null, несовместимом, потерянном, удалённом или чужом токене; OUT_OF_MEMORY при нехватке лимита/выделения; статус провайдера передаётся. По атомарному договору провайдера ошибка сохраняет текстуру и активное MSAA-состояние; успех помечает затронутую активную цель dirty. Без нового удерживаемого хранилища и передачи владения. Не удалять image до возврата; повторное использование с совместимыми устройствами. Вызов синхронный; очереди фоновых работ и гостевые события не реализованы.

См. также: [fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md) · [fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.ru.md) · [fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.ru.md) · [Tutorial](../examples/embedding/graphics_atf/README.ru.md).

[Произвольный начальный mip](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_image_decode` | function | [include/flashvm/graphics_atf.h:103](../include/flashvm/graphics_atf.h#L103) |
| `fvm_graphics_atf_image_destroy` | function | [include/flashvm/graphics_atf.h:120](../include/flashvm/graphics_atf.h#L120) |
| `fvm_graphics_atf_image_info` | function | [include/flashvm/graphics_atf.h:113](../include/flashvm/graphics_atf.h#L113) |
| `fvm_graphics_texture_upload_atf_image` | function | [include/flashvm/graphics_atf.h:134](../include/flashvm/graphics_atf.h#L134) |
| `FVM_GraphicsAtfImage` | struct | [src/capi/graphics_atf_image_private.h:12](../src/capi/graphics_atf_image_private.h#L12) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:61](../src/capi/graphics_device_internal.h#L61) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
