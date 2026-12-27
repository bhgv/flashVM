# Переносимый хост касаний C90

[English](README.md) · [API](../../../doc/AVM2_TOUCH_EVENT.ru.md) · [Исходник](main.c) · [Пример AS3](../../actionscript/swf10_touch/README.ru.md)

Включите примеры в обычной сборке и выполните:

```sh
cmake --build . --target flashvm_examples_embedding_touch_input_main
./flashvm_examples_embedding_touch_input_main
```

Без фильма пример проверяет, что не создаётся фиктивная цель касания.
Передайте путь к фильму из TouchMovie.as: пример загружает его,
устанавливает стандартную библиотеку, запускает первый кадр и
чередует два ID контактов. Хост явно задаёт последовательность фаз.

```sh
./flashvm_examples_embedding_touch_input_main /tmp/TouchMovie.swf
```

Пример передаёт синтетические отсчёты, а не системные события.
Физический датчик и оконный SDK не нужны.
API: [fvm_context_set_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L30), [fvm_input_dispatch_touch](../../../include/flashvm/touch.h#L48),
[fvm_load_memory](../../../include/flashvm/flashvm.h#L90), [fvm_swf_root](../../../include/flashvm/swf.h#L146), [fvm_movieclip_advance](../../../include/flashvm/movieclip.h#L167) и приём trace.
См. [API касаний](../../../doc/AVM2_TOUCH_EVENT.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:30](../../../include/flashvm/avm2_api_profile.h#L30) |
| `fvm_input_dispatch_touch` | function | [include/flashvm/touch.h:48](../../../include/flashvm/touch.h#L48) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../../../include/flashvm/movieclip.h#L167) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../../../include/flashvm/swf.h#L146) |
<!-- source-links:end -->
