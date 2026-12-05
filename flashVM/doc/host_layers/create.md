# `fvm_host_layers_create`

[Русская версия](create.ru.md) · [Host layer API](../HOST_LAYERS.md)

Include `flashvm/host_layers.h` and link the FlashVM library. Call
`fvm_host_layers_create(&layers)` to allocate an empty owner-thread cache.
`out` points to a writable `FVM_HostLayers *`. On [`FVM_OK`](../../include/flashvm/flashvm.h#L44) it receives an owned
cache. A null output returns [`FVM_INVALID_ARGUMENT`](../../include/flashvm/flashvm.h#L47). Allocation failure
returns [`FVM_OUT_OF_MEMORY`](../../include/flashvm/flashvm.h#L46) and preserves `*out`. The call allocates cache state
and uses no VM context or window. Free a successful result with
[`fvm_host_layers_destroy`](destroy.md).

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
| `FVM_HostLayers` | struct | [src/render/movie_layer_scene.cpp:96](../../src/render/movie_layer_scene.cpp#L96) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
