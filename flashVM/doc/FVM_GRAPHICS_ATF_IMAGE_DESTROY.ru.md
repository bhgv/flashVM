# fvm_graphics_atf_image_destroy

[English](FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) · [ATF](GRAPHICS_ATF.ru.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image.c)

```c
#include <flashvm/graphics_atf.h>
void fvm_graphics_atf_image_destroy(FVM_GraphicsAtfImage *image);
```

Освободить единое собственное выделение, выданное успешным decode. NULL допускается. Без результата или callback; текстуры не удаляются. Не передавать удалённый или чужой указатель. Допустим любой поток после синхронизации, исключающей чтение и upload. Вызывающий сам обнуляет свой указатель; копии указателей не меняются. Жизнь не зависит от VM или графического устройства.

См. также: [fvm_graphics_atf_image_decode](FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md) · [fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.ru.md) · [fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.ru.md) · [Tutorial](../examples/embedding/graphics_atf/README.ru.md).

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
<!-- source-links:end -->
