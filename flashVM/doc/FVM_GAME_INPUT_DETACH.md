# fvm_game_input_detach

[Русская версия](FVM_GAME_INPUT_DETACH.ru.md) · [Overview](GAME_INPUT_HOST.md)

Remove one live connection, compacting enumeration order.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_detach(FVM_Context *context, FVM_GameInputHandle handle);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L379) owned by the calling thread. handle is the nonzero context-local token returned by attach. Other device tokens are unchanged. Reconnecting even the same ID creates a new token.

## Result and errors

OK; NOT_FOUND for stale/missing connection; INVALID_ARGUMENT for zero token or unusable context.

## Ownership, threading and availability

C89/C++98, flashvm library. Owner thread only; not during collection/teardown. Input permissions and OS devices belong to the host. The operation does not run guest code or open devices; copied state belongs to the context. No SDL/Clutter/GUI dependency.

[Source-built test](../tests/game_input.c) · [Implementation](../src/multimedia/input/game_input.cpp) · [Header](../include/flashvm/game_input.h).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_game_input_detach` | function | [include/flashvm/game_input.h:73](../include/flashvm/game_input.h#L73) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
