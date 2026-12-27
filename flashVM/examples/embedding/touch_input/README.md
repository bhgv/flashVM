# Portable C90 touch host

[Русский](README.ru.md) · [API](../../../doc/AVM2_TOUCH_EVENT.md) · [Source](main.c) · [AS3 example](../../actionscript/swf10_touch/README.md)

Enable examples in the ordinary build and run:

```sh
cmake --build . --target flashvm_examples_embedding_touch_input_main
./flashvm_examples_embedding_touch_input_main
```

Without a movie the example checks that no touch target is invented.
Pass the path to a movie built from TouchMovie.as to load it, install
the standard library, run the first frame and deliver two interleaved
contact IDs. The owning host supplies the exact phase sequence. It declares
capacity 2 and requests TOUCH_POINT, then verifies both values through the
[Multitouch C API](../../../doc/AVM2_MULTITOUCH.md). This is a synthetic
capability declaration, not hardware detection.

```sh
./flashvm_examples_embedding_touch_input_main /tmp/TouchMovie.swf
```

Pass the additional `--queued` argument before the movie path to copy all
samples into the common FIFO and then deliver them using [`fvm_input_pump`](../../../include/flashvm/input_queue.h#L77).
Without a movie, capture succeeds and pump reports [FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49).

```sh
./flashvm_examples_embedding_touch_input_main --queued /tmp/TouchMovie.swf
```

Build and validate the movie from AS3 without tracking a SWF. From the
build directory, with absolute FlashVM root and pinned Ruffle/ASC paths:

```sh
python3 "$ROOT/flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py" \
  --runner "$PWD/flashvm_tests_avm2_touch" --ruffle "$RUFFLE" \
  --swf-version 10 --optimized true --export-swf "$PWD/TouchMovie.swf" \
  "$ROOT/flashVM/examples/actionscript/swf10_touch/TouchMovie.as"
./flashvm_examples_embedding_touch_input_main "$PWD/TouchMovie.swf"
./flashvm_examples_embedding_touch_input_main --queued "$PWD/TouchMovie.swf"
```

Build `flashvm_tests_avm2_touch` first with tests enabled.
The SWF is exported only after successful validation; keep it in the
build directory, never in Git.

The example sends synthetic samples, not OS input; no physical sensor
or window SDK is required. API: [fvm_context_set_avm2_api_profile](../../../include/flashvm/avm2_api_profile.h#L32),
[fvm_input_dispatch_touch](../../../include/flashvm/touch.h#L48), [fvm_input_enqueue_touch](../../../include/flashvm/input_queue.h#L56), [fvm_input_pump](../../../include/flashvm/input_queue.h#L77), [fvm_load_memory](../../../include/flashvm/flashvm.h#L90), [fvm_swf_root](../../../include/flashvm/swf.h#L146),
[fvm_movieclip_advance](../../../include/flashvm/movieclip.h#L167), and the trace sink. See [touch API](../../../doc/AVM2_TOUCH_EVENT.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:32](../../../include/flashvm/avm2_api_profile.h#L32) |
| `fvm_input_dispatch_touch` | function | [include/flashvm/touch.h:48](../../../include/flashvm/touch.h#L48) |
| `fvm_input_enqueue_touch` | function | [include/flashvm/input_queue.h:56](../../../include/flashvm/input_queue.h#L56) |
| `fvm_input_pump` | function | [include/flashvm/input_queue.h:77](../../../include/flashvm/input_queue.h#L77) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../../../include/flashvm/movieclip.h#L167) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../../../include/flashvm/swf.h#L146) |
<!-- source-links:end -->
