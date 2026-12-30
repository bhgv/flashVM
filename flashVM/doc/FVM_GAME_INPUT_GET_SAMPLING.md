# fvm_game_input_get_sampling

[Русская версия](FVM_GAME_INPUT_GET_SAMPLING.ru.md) · [Overview](GAME_INPUT_HOST.md)

Read effective device enable and requested interval before polling a physical
controller. This query does not request permissions or read the hardware.

## Syntax

```c
#include "flashvm/game_input.h"
FVM_Result fvm_game_input_get_sampling(FVM_Context *context, FVM_GameInputHandle handle,
    int *enabled, unsigned long *interval);
```

## Arguments

context: live owner-thread context. handle: live nonzero connection token.
enabled: writable int, set to 1 only when guest requested enabled and host
usability is true, otherwise 0. interval: writable unsigned long, set to the
guest's requested interval in ms (0..2147483647, default 0). Zero requests
sampling at real frames. Both outputs are mandatory.

## Result and errors

OK; INVALID_ARGUMENT for invalid context, zero token or NULL output;
NOT_FOUND for unknown/retired token. Error leaves both outputs unchanged.

## Ownership and threading

Available from 0.2788, C89/C++98, flashvm library. Owner thread only, outside
GC and teardown. No allocation, callbacks or retained output pointers.

## Example

If the query returns OK with enabled=1, poll the controller and offer a
complete snapshot with the monotonic host time. The scheduler determines
whether it becomes a sample. If disabled, do not offer values.

[Offer](FVM_GAME_INPUT_OFFER.md) · [Guest API](AVM2_GAME_INPUT.md) ·
[native fixture](../tests/game_input.c) · [implementation](../src/multimedia/input/game_input_sampling.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `fvm_game_input_get_sampling` | function | [include/flashvm/game_input.h:125](../include/flashvm/game_input.h#L125) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
