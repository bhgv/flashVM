# fvm_movieclip_stage_attached

[Русский](FVM_MOVIECLIP_STAGE_ATTACHED.ru.md) · [MovieClipLoader](AVM1_MOVIE_LOADER.md) · [Queue callback](FVM_AVM1_SET_MOVIE_REQUEST.md)

Use `fvm_movieclip_stage_attached()` to verify that an asynchronous movie
request still belongs to the host's stage before installing its content.
Include `flashvm/movieclip.h` and link FlashVM.

```c
FVM_Result fvm_movieclip_stage_attached(FVM_Context *context, FVM_Object *clip,
                                       FVM_Object *root, int *out);
```

Pass a live owner `context`, the target `clip`, the level-zero `root` and
the address of an `int` as `out`. Both objects are borrowed native MovieClip
instances. Retain them for the duration of this call. Invoke it on the
owner thread outside collection or teardown.

On [`FVM_OK`](../include/flashvm/flashvm.h#L44), the integer is one for a target in the native root's display
tree or in any of its reserved numbered levels. An absent or detached
target yields zero. Passing a clip other than the stage root as `root`
queries only its native ancestry. An invalid clip, context or ancestry
returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Allocating a native property key may
return [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). The query makes no script calls and does
not change the stage.

The desktop first pins and queues the target. At the installation safe
point it calls `fvm_movieclip_stage_attached(context, target, root, &attached)`
before replacing the target's content. A target with `attached == 0` is
discarded from the queue.
[Declaration](../include/flashvm/movieclip.h) · [Request service](../frontend/common/player_impl/resource_service.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:345](../src/core/runtime.hpp#L345) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_stage_attached` | function | [include/flashvm/movieclip.h:287](../include/flashvm/movieclip.h#L287) |
| `FVM_Object` | struct | [src/core/runtime.hpp:210](../src/core/runtime.hpp#L210) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
