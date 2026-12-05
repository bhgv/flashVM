# `fvm_host_layers_get`

[Русская версия](get.ru.md) · [Host layer API](../HOST_LAYERS.md)

Include `flashvm/host_layers.h` and link FlashVM. After a successful update,
call `fvm_host_layers_get(layers, index, &image)` for each index starting at
zero. `layers` is borrowed on its owner thread. `image` receives a descriptor
and a read-only pointer to packed straight-alpha RGBA8 rows. `stride` is in
bytes, `width` and `height` in pixels. `world` transforms those local pixels
into stage coordinates. Honor `visible` and use `opacity` in the range 0–255.
Upload pixels when `revision` changes for the slot. Consume the data before the
next successful update or cache destruction.

[`FVM_OK`](../../include/flashvm/flashvm.h#L44) fills the output. [`FVM_NOT_FOUND`](../../include/flashvm/flashvm.h#L49) marks the end, including an empty
cache. Null arguments return [`FVM_INVALID_ARGUMENT`](../../include/flashvm/flashvm.h#L47). Both errors preserve the
output. This call does no allocation or drawing.

[Declaration](../../include/flashvm/host_layers.h) · [Update the cache](update.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_host_layers_get` | function | [include/flashvm/host_layers.h:66](../../include/flashvm/host_layers.h#L66) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../../include/flashvm/flashvm.h#L44) |
<!-- source-links:end -->
