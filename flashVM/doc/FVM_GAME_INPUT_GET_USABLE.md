# fvm_game_input_get_usable

[Русская версия](FVM_GAME_INPUT_GET_USABLE.ru.md) · [Overview](GAME_INPUT_HOST.md)

Read host usability of one live connection, independently of the guest's
enabled flag or provider-level support.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_get_usable(FVM_Context *context, FVM_GameInputHandle handle, int *out);
```

## Arguments

context: live [`FVM_Context`](../src/core/runtime.hpp#L379) owned by the calling thread. handle: nonzero live
connection token from attach. out: writable int, 0 temporarily unavailable
or 1 usable on success.

## Result and errors

OK; NOT_FOUND for unknown/retired token; INVALID_ARGUMENT for null out,
zero token or invalid context. The output remains unchanged on error.

## Ownership, threading and availability

Available from 0.2787, C89/C++98, flashvm library. Owner thread only, outside
collection and teardown. No allocation, callbacks or retained output pointer.
The query does not request permissions or probe hardware.

## Example

Query the token before submitting a host sample; publish only when the query
succeeds and out is 1. This is the current declared state, not a guarantee
that the underlying hardware will still work on the next OS call.

[Setter](FVM_GAME_INPUT_SET_USABLE.md) · [C90 fixture](../tests/game_input.c)
· [Implementation](../src/multimedia/input/game_input.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_game_input_get_usable` | function | [include/flashvm/game_input.h:85](../include/flashvm/game_input.h#L85) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
