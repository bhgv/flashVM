# fvm_game_input_set_usable

[Русская версия](FVM_GAME_INPUT_SET_USABLE.ru.md) · [Overview](GAME_INPUT_HOST.md)

Set whether a still-connected controller can deliver samples, without removing
its identity or changing enumeration.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_set_usable(FVM_Context *context, FVM_GameInputHandle handle, int usable);
```

## Arguments

context: live [`FVM_Context`](../src/core/runtime.hpp#L379) owned by the calling thread. handle: nonzero
connection token returned by attach. usable: 0 if temporarily unreadable,
1 if usable (initial state). All other values are rejected.

## Result and errors

OK; NOT_FOUND for unknown/retired token; INVALID_ARGUMENT for zero token,
invalid context or flag. A repeated state is a no-op. No allocation.
Transitions clear pending control CHANGE flags; they preserve metadata and
last sample. Publication rejects an unusable token with UNSUPPORTED.

## Ownership, threading and availability

Available from 0.2787, C89/C++98, flashvm library. Owner thread only, outside
collection and teardown. No script runs and no OS devices are opened. The host
detects loss and recovery; the [guest lifecycle bridge](AVM2_GAME_INPUT.md)
reports DEVICE_UNUSABLE at the next owner poll, not inside this call.

## Example

After a driver reports temporary loss, set usable to 0; after reacquiring it,
set it to 1 and publish the next complete sample, checking errors at each
step. Do not detach unless the connection actually disappears.

[Getter](FVM_GAME_INPUT_GET_USABLE.md) · [Publish](FVM_GAME_INPUT_PUBLISH.md)
· [C90 fixture](../tests/game_input.c) · [Implementation](../src/multimedia/input/game_input.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_game_input_set_usable` | function | [include/flashvm/game_input.h:80](../include/flashvm/game_input.h#L80) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
