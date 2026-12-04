# fvm_avm1_movie_load_event

[Русский](FVM_AVM1_MOVIE_LOAD_EVENT.ru.md) · [MovieClipLoader tutorial](AVM1_MOVIE_LOADER.md) · [Queue registration](FVM_AVM1_SET_MOVIE_REQUEST.md)

Update a live target's byte counts and deliver the corresponding
MovieClipLoader notification. Include `flashvm/avm1_movie_loader.h`
and link FlashVM.

```c
FVM_Result fvm_avm1_movie_load_event(FVM_Context *context,
                                    FVM_Object *loader, FVM_Object *target,
                                    unsigned int phase, size_t received,
                                    size_t total, const char *error,
                                    unsigned int http_status);
```

`context`, `loader` and `target` belong to one live context. Keep
borrowed objects pinned for a pending transfer. `received` and `total`
are byte counts up to [`FVM_MOVIECLIP_CONTENT_MAX_BYTES`](../include/flashvm/movieclip.h#L55). Use zero for
an unknown total. `http_status` gives the response status or zero
when unavailable. SWF 8 forwards it on completion and error.

| Phase | When to deliver it |
| --- | --- |
| [`FVM_AVM1_MOVIE_LOAD_START`](../include/flashvm/avm1_movie_loader.h#L14) | Before transfer updates. Typically both counts start at zero. |
| [`FVM_AVM1_MOVIE_LOAD_PROGRESS`](../include/flashvm/avm1_movie_loader.h#L15) | As byte counts change. |
| [`FVM_AVM1_MOVIE_LOAD_COMPLETE`](../include/flashvm/avm1_movie_loader.h#L16) | Once the host has installed the content with `fvm_movieclip_replace_resource()`. |
| [`FVM_AVM1_MOVIE_LOAD_ERROR`](../include/flashvm/avm1_movie_loader.h#L17) | When transfer or import fails. Supply a null-terminated `error` such as `URLNotFound`. |

Pass null for `error` in other phases. The call borrows the error
text for its duration. Completion decodes the query of the installed
resource's source URL and schedules `onLoadInit` for the clip's first frame.
The call may execute script listeners
synchronously. Deliver it at a safe point on the owner thread with no
transport lock held, since a listener can queue another request.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means the update and event were processed.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) covers an invalid context, loader, target, phase,
missing error text, invalid query encoding or oversized counters. The call can report
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) or a listener execution error. The caller owns
request lifetime and drops updates for cancelled requests.

For example, after a successful local import of `size` bytes, deliver
[`FVM_AVM1_MOVIE_LOAD_COMPLETE`](../include/flashvm/avm1_movie_loader.h#L16) with `received` and `total` both set to
`size`, a null error and status zero. Advance the target's timeline to
deliver its init event.
[Declaration](../include/flashvm/avm1_movie_loader.h) · [Desktop delivery](../frontend/common/player_impl/resource_service.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_MOVIE_LOAD_COMPLETE` | macro / define | [include/flashvm/avm1_movie_loader.h:16](../include/flashvm/avm1_movie_loader.h#L16) |
| `FVM_AVM1_MOVIE_LOAD_ERROR` | macro / define | [include/flashvm/avm1_movie_loader.h:17](../include/flashvm/avm1_movie_loader.h#L17) |
| `fvm_avm1_movie_load_event` | function | [include/flashvm/avm1_movie_loader.h:37](../include/flashvm/avm1_movie_loader.h#L37) |
| `FVM_AVM1_MOVIE_LOAD_PROGRESS` | macro / define | [include/flashvm/avm1_movie_loader.h:15](../include/flashvm/avm1_movie_loader.h#L15) |
| `FVM_AVM1_MOVIE_LOAD_START` | macro / define | [include/flashvm/avm1_movie_loader.h:14](../include/flashvm/avm1_movie_loader.h#L14) |
| `FVM_Context` | struct | [src/core/runtime.hpp:301](../src/core/runtime.hpp#L301) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MOVIECLIP_CONTENT_MAX_BYTES` | macro / define | [include/flashvm/movieclip.h:55](../include/flashvm/movieclip.h#L55) |
| `fvm_movieclip_replace_resource` | function | [include/flashvm/movieclip.h:269](../include/flashvm/movieclip.h#L269) |
| `FVM_Object` | struct | [src/core/runtime.hpp:170](../src/core/runtime.hpp#L170) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
