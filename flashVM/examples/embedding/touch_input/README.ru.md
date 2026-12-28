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
чередует два ID контактов. Хост явно задаёт последовательность фаз,
заявляет ёмкость 2, запрашивает TOUCH_POINT и проверяет оба значения
через [C API Multitouch](../../../doc/AVM2_MULTITOUCH.ru.md). Это синтетическая
декларация возможностей, а не обнаружение оборудования.

```sh
./flashvm_examples_embedding_touch_input_main /tmp/TouchMovie.swf
```

Передайте дополнительный параметр `--queued` перед путём к фильму,
чтобы сначала скопировать все отсчёты в общую FIFO, затем доставить их
пакетом через [`fvm_input_pump`](../../../include/flashvm/input_queue.h#L77). Без фильма проверяется доставка ошибки
[FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49) при pump; сама постановка корректного отсчёта успешна.

```sh
./flashvm_examples_embedding_touch_input_main --queued /tmp/TouchMovie.swf
```

Соберите проверенный SWF из AS3, не добавляя его в репозиторий.
В каталоге сборки (укажите абсолютные пути к исходникам FlashVM и
закреплённому Ruffle/ASC):

```sh
python3 "$ROOT/flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py" \
  --runner "$PWD/flashvm_tests_avm2_touch" --ruffle "$RUFFLE" \
  --swf-version 10 --optimized true --export-swf "$PWD/TouchMovie.swf" \
  "$ROOT/flashVM/examples/actionscript/swf10_touch/TouchMovie.as"
./flashvm_examples_embedding_touch_input_main "$PWD/TouchMovie.swf"
./flashvm_examples_embedding_touch_input_main --queued "$PWD/TouchMovie.swf"
```

Сначала соберите цель `flashvm_tests_avm2_touch` с включёнными тестами.
SWF создаётся только после успешной проверки; храните его в каталоге
сборки, не в Git.

Пример передаёт синтетические отсчёты, а не системные события.
Физический датчик и оконный SDK не нужны.
API: [fvm_context_set_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L37), [fvm_input_dispatch_touch](../../../include/flashvm/touch.h#L48), [fvm_input_enqueue_touch](../../../include/flashvm/input_queue.h#L56), [fvm_input_pump](../../../include/flashvm/input_queue.h#L77),
[fvm_load_memory](../../../include/flashvm/flashvm.h#L90), [fvm_swf_root](../../../include/flashvm/swf.h#L146), [fvm_movieclip_advance](../../../include/flashvm/movieclip.h#L167) и приём trace.
См. [API касаний](../../../doc/AVM2_TOUCH_EVENT.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:37](../../../include/flashvm/avm2_api_profile.h#L37) |
| `fvm_input_dispatch_touch` | function | [include/flashvm/touch.h:48](../../../include/flashvm/touch.h#L48) |
| `fvm_input_enqueue_touch` | function | [include/flashvm/input_queue.h:56](../../../include/flashvm/input_queue.h#L56) |
| `fvm_input_pump` | function | [include/flashvm/input_queue.h:77](../../../include/flashvm/input_queue.h#L77) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../../../include/flashvm/movieclip.h#L167) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../../../include/flashvm/swf.h#L146) |
<!-- source-links:end -->
