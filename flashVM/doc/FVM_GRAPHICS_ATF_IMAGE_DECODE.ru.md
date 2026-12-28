# fvm_graphics_atf_image_decode

[English](FVM_GRAPHICS_ATF_IMAGE_DECODE.md) · [ATF](GRAPHICS_ATF.ru.md) · [C header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_image.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_atf_image_decode(const void *data, size_t available_bytes,
    size_t max_rgba_bytes, FVM_GraphicsAtfImage **out);
```

Проверяет и декодирует точный raw-префикс ATF из стабильного data. available_bytes — доступная длина с сигнатуры; байты вне префикса игнорируются. max_rgba_bytes ограничивает плотный декодированный префикс в байтах (не длину входа), без фиксированного дескриптора, стека и накладных расходов аллокатора. Точный лимит пикселей можно узнать через probe. Успех передаёт новое неизменяемое изображение без удержания data/устройства. INVALID_ARGUMENT — отсутствующий указатель или неверная разметка, включая ошибочный дифференциальный ETC1; UNSUPPORTED — исключённый формат или неполные представления; OUT_OF_MEMORY — лимит, переполнение размера или отказ выделения. При ошибке *out неизменен. Без I/O/callback, устройства и VM. Вызов из рабочего потока допустим при стабильности входа до возврата; передача владения с синхронизацией. Освободить один раз через destroy.

См. также: [fvm_graphics_atf_image_info](FVM_GRAPHICS_ATF_IMAGE_INFO.ru.md) · [fvm_graphics_atf_image_destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [fvm_graphics_texture_upload_atf_image](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md) · [Probe](FVM_GRAPHICS_ATF_PROBE.ru.md) · [Tutorial](../examples/embedding/graphics_atf/README.ru.md).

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
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
