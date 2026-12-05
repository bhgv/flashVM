# `fvm_host_layers_destroy`

[English](destroy.md) · [API слоёв хоста](../HOST_LAYERS.ru.md)

Подключите `flashvm/host_layers.h` и FlashVM. Вызовите
`fvm_host_layers_destroy(layers)` в потоке владельца вне обновления, когда
заимствованные изображения больше не нужны. `layers` принадлежит вызывающему
и был получен из [`fvm_host_layers_create`](create.ru.md). Вызов освобождает кэш
и завершает доступ ко всем заимствованным изображениям. Допускается null.
Вызов не возвращает значение и не требует контекста VM. Текстурами управляет хост.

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
<!-- source-links:end -->
