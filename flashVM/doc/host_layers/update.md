# `fvm_host_layers_update`

[Русская версия](update.ru.md) · [Host layer API](../HOST_LAYERS.md)

Include `flashvm/host_layers.h` and link FlashVM. Call
`fvm_host_layers_update(layers, context, root)` on the VM owner thread.
`layers` is the writable cache, `context` is the active VM context and
`root` is its retained stage MovieClip. Capture may perform ordinary MovieClip
property reads. It neither advances the playhead nor calls the presenter.

[`FVM_OK`](../../include/flashvm/flashvm.h#L44) commits the complete new frame and expires previous borrowed pixels.
Read the result with [`fvm_host_layers_get`](get.md). [`FVM_UNSUPPORTED`](../../include/flashvm/flashvm.h#L48) preserves
the last frame and asks the caller to render this update through the ordinary
full-frame path. It covers unsupported scene structure and cache limits.
[`FVM_INVALID_ARGUMENT`](../../include/flashvm/flashvm.h#L47) covers null or foreign handles, an inactive context or
a reentrant update. Allocation errors report [`FVM_OUT_OF_MEMORY`](../../include/flashvm/flashvm.h#L46). Other
capture and drawing errors propagate. Aborted updates retain the old images.

[Declaration](../../include/flashvm/host_layers.h) · [Clutter3D example](../../examples/frontends/clutter3d/layer_view.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_host_layers_get` | function | [include/flashvm/host_layers.h:66](../../include/flashvm/host_layers.h#L66) |
| `fvm_host_layers_update` | function | [include/flashvm/host_layers.h:57](../../include/flashvm/host_layers.h#L57) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
