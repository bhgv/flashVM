# `fvm_host_layers_get`

[English](get.md) · [API слоёв хоста](../HOST_LAYERS.ru.md)

Подключите `flashvm/host_layers.h` и FlashVM. После успешного обновления
вызывайте `fvm_host_layers_get(layers, index, &image)` для индексов от нуля.
`layers` заимствуется в потоке владельца. В `image` записывается описание и
указатель для чтения упакованных строк RGBA8 с прямой альфой. `stride` измеряется
в байтах, `width` и `height` в пикселях. `world` переводит локальные пиксели на
сцену. Учитывайте `visible` и альфу `opacity` от 0 до 255. Загружайте текстуру
при изменении `revision` для этой позиции. Завершите чтение пикселей до
успешного обновления или освобождения кэша.

[`FVM_OK`](../../include/flashvm/flashvm.h#L44) заполняет выход. [`FVM_NOT_FOUND`](../../include/flashvm/flashvm.h#L49) завершает обход, в том числе у пустого
кэша. Для пустых аргументов результат [`FVM_INVALID_ARGUMENT`](../../include/flashvm/flashvm.h#L47). Обе ошибки
сохраняют выход. Вызов не выделяет память и не рисует.

[Объявление](../../include/flashvm/host_layers.h) · [Обновление кэша](update.ru.md)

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
