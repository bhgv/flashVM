# Переносимый курсор C90

[English](README.md) · [API](../../../doc/AVM2_MOUSE_CURSOR.ru.md) · [Исходник](main.c)

Два независимых контекста без SDL, GTK и системного окна. В первом
объявляется поддержка указателя, устанавливается HAND и скрытие,
затем IBEAM и показ. Снимки второго контекста неизменны.

В сборке с включёнными примерами:

```sh
cmake --build . --target flashvm_examples_embedding_cursor_state_main
./flashvm_examples_embedding_cursor_state_main
```

API: [`fvm_input_get_cursor_state`](../../../include/flashvm/mouse.h#L110), [`fvm_input_set_cursor_kind`](../../../include/flashvm/mouse.h#L129),
[`fvm_input_set_cursor_persistent`](../../../include/flashvm/mouse.h#L136), [`fvm_input_set_cursor_visible`](../../../include/flashvm/mouse.h#L79),
создание и уничтожение VM. См. [контракт](../../../doc/AVM2_MOUSE_CURSOR.ru.md)
и [AS3](../../actionscript/swf10_mouse_cursor/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_input_get_cursor_state` | function | [include/flashvm/mouse.h:110](../../../include/flashvm/mouse.h#L110) |
| `fvm_input_set_cursor_kind` | function | [include/flashvm/mouse.h:129](../../../include/flashvm/mouse.h#L129) |
| `fvm_input_set_cursor_persistent` | function | [include/flashvm/mouse.h:136](../../../include/flashvm/mouse.h#L136) |
| `fvm_input_set_cursor_visible` | function | [include/flashvm/mouse.h:79](../../../include/flashvm/mouse.h#L79) |
<!-- source-links:end -->
