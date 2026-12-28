# fvm_graphics_atf_image_info

[English](FVM_GRAPHICS_ATF_IMAGE_INFO.md) · [ATF](GRAPHICS_ATF.ru.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_atf_image_info(const FVM_GraphicsAtfImage *image,
    FVM_GraphicsAtfInfo *out);
```

image заимствовано и должно быть живым. Установить out->struct_size = sizeof(*out). Успех копирует точную длину входного префикса, тег формата, ширину/высоту в пикселях, число граней, число сохранённых mip и объём плотных декодированных байтов. INVALID_ARGUMENT при null или неверном размере структуры; out неизменен при отказе. Без выделения, I/O, доступа к устройству и передачи владения. Параллельное чтение опубликованного неизменяемого изображения допускается при исключении удаления вызывающим. По размерам создать текстуру, по числу уровней выбрать публикацию без scratch.

См. также: [fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md) · [fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.ru.md) · [Tutorial](../examples/embedding/graphics_atf/README.ru.md).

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
| `FVM_GraphicsAtfInfo` | struct | [include/flashvm/graphics_atf.h:27](../include/flashvm/graphics_atf.h#L27) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
