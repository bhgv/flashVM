# fvm_avm1_set_movie_request

[Русский](FVM_AVM1_SET_MOVIE_REQUEST.ru.md) · [MovieClipLoader tutorial](AVM1_MOVIE_LOADER.md) · [Event delivery](FVM_AVM1_MOVIE_LOAD_EVENT.md)

Install the host queue callback for the ActionScript methods `loadClip()`
and `unloadClip()`. Include `flashvm/avm1_movie_loader.h` and link FlashVM.

```c
FVM_Result fvm_avm1_set_movie_request(FVM_Context *context,
                                     FVM_AVM1MovieRequest request,
                                     void *userdata);
```

`context` is the live owner context with its standard objects installed
before script execution. `request` is invoked synchronously on that
context's owner thread. The callback receives the context, loader, target,
URL bytes, URL byte count and `userdata`. A null loader selects numbered
navigation without MovieClipLoader events. A null URL with a count of zero
selects unload. Return [`FVM_OK`](../include/flashvm/flashvm.h#L44) when the queue accepts the operation.
The ActionScript method reports true for acceptance and false for a
decline. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) propagates as a VM error.

Copy the counted URL and pin the target and any supplied loader with `fvm_gc_pin()`
if the queue retains them. Perform I/O outside the callback. At a safe
point on the owner thread, report transfer events with
`fvm_avm1_movie_load_event()` when the loader is supplied. Release the pins when the request has
finished or is cancelled.

The context borrows `userdata` until the next registration or context
destruction. Passing a null callback and null userdata disables new
requests. The host manages cancellation of its existing queue. The function
returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on registration and [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for an invalid
context state or a null callback accompanied by nonnull userdata.

The desktop binding demonstrates queue registration. Call
`fvm_avm1_set_movie_request(context, 0, 0)` to disable requests while
keeping the context alive.
[Declaration](../include/flashvm/avm1_movie_loader.h) · [Desktop binding](../frontend/common/player_impl/navigation_bindings.inc) · [Stage membership](FVM_MOVIECLIP_STAGE_ATTACHED.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_movie_load_event` | function | [include/flashvm/avm1_movie_loader.h:56](../include/flashvm/avm1_movie_loader.h#L56) |
| `fvm_avm1_set_movie_request` | function | [include/flashvm/avm1_movie_loader.h:31](../include/flashvm/avm1_movie_loader.h#L31) |
| `FVM_AVM1MovieRequest` | callback typedef | [include/flashvm/avm1_movie_loader.h:26](../include/flashvm/avm1_movie_loader.h#L26) |
| `FVM_Context` | struct | [src/core/runtime.hpp:344](../src/core/runtime.hpp#L344) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
