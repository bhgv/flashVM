# fvm_game_input_set_available

[Русская версия](FVM_GAME_INPUT_SET_AVAILABLE.ru.md) · [Overview](GAME_INPUT_HOST.md)

Declare whether this context has a host controller provider.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_set_available(FVM_Context *context, int available);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L379) owned by the calling thread. available: exactly 0 or 1. Initially 0. Enabling lazily allocates the bounded registry; repeated enabling keeps current devices. Disabling logically detaches all devices and retains the token counter. No callback or OS operation.

## Result and errors

OK; INVALID_ARGUMENT for invalid state/flag; OUT_OF_MEMORY if registry allocation fails.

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
| `fvm_game_input_set_available` | function | [include/flashvm/game_input.h:51](../include/flashvm/game_input.h#L51) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
