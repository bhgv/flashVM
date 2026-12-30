# fvm_game_input_status

[Русская версия](FVM_GAME_INPUT_STATUS.ru.md) · [Overview](GAME_INPUT_HOST.md)

Read host availability together with the connected device count.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_status(FVM_Context *context, int *available, unsigned int *count);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L381) owned by the calling thread. available and count are required output pointers. A context without a provider returns 0,0. A supported provider with no devices returns 1,0.

## Result and errors

OK or INVALID_ARGUMENT; no allocation.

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
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `fvm_game_input_status` | function | [include/flashvm/game_input.h:57](../include/flashvm/game_input.h#L57) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
