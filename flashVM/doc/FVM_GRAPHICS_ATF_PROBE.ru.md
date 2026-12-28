# fvm_graphics_atf_probe

[English](FVM_GRAPHICS_ATF_PROBE.md) · [ATF](GRAPHICS_ATF.ru.md) · [Header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_parse.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_atf_probe(const void *data, size_t available_bytes,
    FVM_GraphicsAtfInfo *out);
```

Передать ненулевой стабильный вход доступной длины available_bytes с начала ATF. Установить out->struct_size = sizeof(*out). Успех копирует encoded_bytes (весь объявленный префикс), формат, ширину/высоту в пикселях, грани, уровни и объём RGBA. Без выделения, I/O и устройства; независимо от потока. При отказе out неизменен. INVALID_ARGUMENT — сигнатура, размеры, разметка, длины или указатель; UNSUPPORTED — не-raw/расширенный формат или нет полного DXT либо допустимого ETC1 (непрозрачный тег 3 или двухплоскостный тег 5). format — тег ATF, а не выбранный кодек. Probe проверяет длины, не дифференциальные цвета ETC1: их проверяет upload. Байты за префиксом игнорируются.

[Runnable example](../examples/embedding/graphics_atf/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:57](../include/flashvm/graphics_atf.h#L57) |
| `FVM_GraphicsAtfInfo` | struct | [include/flashvm/graphics_atf.h:26](../include/flashvm/graphics_atf.h#L26) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
