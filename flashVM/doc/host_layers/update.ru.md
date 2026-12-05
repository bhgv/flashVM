# `fvm_host_layers_update`

[English](update.md) · [API слоёв хоста](../HOST_LAYERS.ru.md)

Подключите `flashvm/host_layers.h` и FlashVM. Вызовите
`fvm_host_layers_update(layers, context, root)` в потоке владельца VM. `layers`
указывает на обновляемый кэш, `context` на активный контекст, `root` на
удерживаемый MovieClip сцены. Запись читает обычные свойства MovieClip. Она
не двигает указатель таймлайна и не вызывает вывод кадра.

[`FVM_OK`](../../include/flashvm/flashvm.h#L44) принимает полный кадр и прекращает заимствование старых пикселей.
Прочитайте кадр через [`fvm_host_layers_get`](get.ru.md). При [`FVM_UNSUPPORTED`](../../include/flashvm/flashvm.h#L48)
прошлый кадр сохраняется. Для текущей сцены используйте обычную растеризацию.
Эта ошибка включает сложную структуру сцены и ограничения кэша.
[`FVM_INVALID_ARGUMENT`](../../include/flashvm/flashvm.h#L47) означает пустой или чужой указатель, неактивный контекст
или повторный вход. При нехватке памяти результат [`FVM_OUT_OF_MEMORY`](../../include/flashvm/flashvm.h#L46).
Остальные ошибки записи и рисования передаются вызывающему. При любой ошибке
прошлые изображения остаются доступны.

[Объявление](../../include/flashvm/host_layers.h) · [Пример Clutter3D](../../examples/frontends/clutter3d/layer_view.c)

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
