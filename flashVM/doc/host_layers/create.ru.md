# `fvm_host_layers_create`

[English](create.md) · [API слоёв хоста](../HOST_LAYERS.ru.md)

Подключите `flashvm/host_layers.h` и библиотеку FlashVM. Вызовите
`fvm_host_layers_create(&layers)` для создания пустого кэша. В `out` передайте
адрес записываемого `FVM_HostLayers *`. При [`FVM_OK`](../../include/flashvm/flashvm.h#L44) туда записывается
принадлежащий вызывающему кэш. Для null результат [`FVM_INVALID_ARGUMENT`](../../include/flashvm/flashvm.h#L47).
При [`FVM_OUT_OF_MEMORY`](../../include/flashvm/flashvm.h#L46) значение `*out` сохраняется. Вызов выделяет состояние
кэша в потоке владельца. Контекст VM и окно ему не нужны. Освободите успешный
результат через [`fvm_host_layers_destroy`](destroy.ru.md).

[Объявление](../../include/flashvm/host_layers.h) · [Пример Clutter3D](../../examples/frontends/clutter3d/layer_view.c)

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
