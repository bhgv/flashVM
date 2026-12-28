# fvm_graphics_texture_upload_atf

[English](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.md) · [ATF](GRAPHICS_ATF.ru.md) · [Header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_upload.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_texture_upload_atf(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, const void *data, size_t available_bytes,
    size_t max_scratch_bytes);
```

На потоке владельца передать живой токен текстуры, стабильные байты ATF и доступную длину. Размеры базы и грани совпадают, число mip цели не меньше входного. max_scratch_bytes — лимит временного выделения, при допуске точно info.bytes цели. Для неполной цепочки (включая явно пустой хвост v2/v3) нужен buffer_read; все изменения одним buffer_upload. При отказе текстура, область и удерживаемые счётчики неизменны по договору провайдера. INVALID_ARGUMENT — неверный токен, диапазон, разметка или структура; UNSUPPORTED — исключённый формат или нет чтения; OUT_OF_MEMORY — лимит scratch/выделение; ошибки callback передаются. Без удержания указателя, async работы или нового токена.

Логическая DXT1/DXT5 требует совпадающий кодек ATF (несовпадение: INVALID_ARGUMENT); обычная RGBA допускает оба. [fvm_graphics_texture_create_encoded](FVM_GRAPHICS_TEXTURE_CREATE_ENCODED.ru.md).

Приоритет полной цепочке DXT; для тегов 3 и 5 допустима полная ETC1 (тег 5: цвет, затем отдельная плоскость альфы). Если обоих полных вариантов нет, использовать полную PVRTC1 4bpp, иначе в v3 — полную ETC2 RGB или EAC RGBA8. Неверная дельта ETC1 — INVALID_ARGUMENT до публикации любых пикселей, даже в последнем mip.

[Runnable example](../examples/embedding/graphics_atf/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_create_encoded` | function | [include/flashvm/graphics_texture.h:74](../include/flashvm/graphics_texture.h#L74) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:83](../include/flashvm/graphics_atf.h#L83) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
