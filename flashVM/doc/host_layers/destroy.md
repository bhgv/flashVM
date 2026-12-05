# `fvm_host_layers_destroy`

[Русская версия](destroy.ru.md) · [Host layer API](../HOST_LAYERS.md)

Include `flashvm/host_layers.h` and link FlashVM. Call
`fvm_host_layers_destroy(layers)` on the owner thread after consuming the last
borrowed image and outside an update. `layers` is the owned cache returned by
[`fvm_host_layers_create`](create.md). The call invalidates every borrowed
image and frees the cache. Null is accepted. It returns no value and needs no
VM context. The caller separately controls native texture ownership.

[Declaration](../../include/flashvm/host_layers.h) · [Clutter3D example](../../examples/frontends/clutter3d/layer_view.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_host_layers_create` | function | [include/flashvm/host_layers.h:39](../../include/flashvm/host_layers.h#L39) |
| `fvm_host_layers_destroy` | function | [include/flashvm/host_layers.h:46](../../include/flashvm/host_layers.h#L46) |
<!-- source-links:end -->
