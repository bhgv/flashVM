# fvm_avm1_movie_level_action

[Русский](FVM_AVM1_MOVIE_LEVEL_ACTION.ru.md) · [Numbered loading](MOVIE_UNLOAD.md) · [Stage membership](FVM_MOVIECLIP_STAGE_ATTACHED.md)

Include `flashvm/avm1_movie_loader.h` and link FlashVM. The function converts
a counted AVM1 string naming a stage level into the native target for an
embedding host's request.

```c
FVM_Result fvm_avm1_movie_level_action(FVM_Context *context, const FVM_Value *selector,
                                      int create, FVM_AVM1MovieLevelAction action,
                                      void *userdata, int *matched);
```

Pass a live owner `context`, a string `selector` such as `"_level7"`,
and the address of an integer as `matched`. The string accepts decimal
level numbers up to [`FVM_AVM1_MOVIE_LEVEL_MAX`](../include/flashvm/avm1_movie_loader.h#L18). A level name sets `matched`
to one. Other string targets leave it zero and return [`FVM_OK`](../include/flashvm/flashvm.h#L44), allowing the
host to try its ordinary clip or host-navigation rules. Nonzero `create`
allows reserving an absent positive level. Missing targets that cannot
be reserved return [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49).

The owner thread calls `action` synchronously with the context, borrowed
target, numeric level and the caller's `userdata`. A callback that keeps the
target must pin it before returning. Use the callback to queue work and
perform I/O or content replacement after returning to an owner safe point.
If the callback declines a new reservation, the level is removed from the
registry and the callback's result propagates. The function may also report
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid inputs or lifecycle and
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) if it cannot allocate a root.

The desktop passes a GetURL2 target and uses the action callback to copy its
URL and pin the destination. An empty movie URL leaves `create` zero and
selects unload in that callback.
[Declaration](../include/flashvm/avm1_movie_loader.h) · [Desktop request](../frontend/common/player_impl/navigation_requests.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_movie_level_action` | function | [include/flashvm/avm1_movie_loader.h:44](../include/flashvm/avm1_movie_loader.h#L44) |
| `FVM_AVM1_MOVIE_LEVEL_MAX` | macro / define | [include/flashvm/avm1_movie_loader.h:18](../include/flashvm/avm1_movie_loader.h#L18) |
| `FVM_AVM1MovieLevelAction` | callback typedef | [include/flashvm/avm1_movie_loader.h:36](../include/flashvm/avm1_movie_loader.h#L36) |
| `FVM_Context` | struct | [src/core/runtime.hpp:344](../src/core/runtime.hpp#L344) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
