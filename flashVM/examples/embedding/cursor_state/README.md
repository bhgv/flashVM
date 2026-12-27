# Portable C90 cursor

[Русский](README.ru.md) · [API](../../../doc/AVM2_MOUSE_CURSOR.md) · [Source](main.c)

Two independent contexts without SDL, GTK or native windows. The first
declares persistent support, requests HAND and hides, then requests IBEAM
and shows. Snapshots of the other context remain unchanged.

Build with examples enabled:

```sh
cmake --build . --target flashvm_examples_embedding_cursor_state_main
./flashvm_examples_embedding_cursor_state_main
```

APIs: [`fvm_input_get_cursor_state`](../../../include/flashvm/mouse.h#L106), [`fvm_input_set_cursor_kind`](../../../include/flashvm/mouse.h#L125),
[`fvm_input_set_cursor_persistent`](../../../include/flashvm/mouse.h#L132), [`fvm_input_set_cursor_visible`](../../../include/flashvm/mouse.h#L75),
VM creation/destruction. See the [contract](../../../doc/AVM2_MOUSE_CURSOR.md)
and [AS3](../../actionscript/swf10_mouse_cursor/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_get_cursor_state` | function | [include/flashvm/mouse.h:106](../../../include/flashvm/mouse.h#L106) |
| `fvm_input_set_cursor_kind` | function | [include/flashvm/mouse.h:125](../../../include/flashvm/mouse.h#L125) |
| `fvm_input_set_cursor_persistent` | function | [include/flashvm/mouse.h:132](../../../include/flashvm/mouse.h#L132) |
| `fvm_input_set_cursor_visible` | function | [include/flashvm/mouse.h:75](../../../include/flashvm/mouse.h#L75) |
<!-- source-links:end -->
