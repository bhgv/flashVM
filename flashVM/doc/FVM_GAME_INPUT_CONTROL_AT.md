# fvm_game_input_control_at

[Русская версия](FVM_GAME_INPUT_CONTROL_AT.ru.md) · [Overview](GAME_INPUT_HOST.md)

Copy a control descriptor and last accepted numeric value.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_control_at(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int index, FVM_GameInputControlInfo *out);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L379) owned by the calling thread. handle identifies this connection; index is zero-based and less than control_count; out is required with exact struct_size. Bounds and value use the host descriptor units (not implicitly normalized).

## Result and errors

OK; NOT_FOUND for missing control/device; INVALID_ARGUMENT for invalid output, zero token or context. No output change on failure. An unusable but connected token still returns copied metadata and the last accepted sample; query usability separately.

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
| `fvm_game_input_control_at` | function | [include/flashvm/game_input.h:103](../include/flashvm/game_input.h#L103) |
| `FVM_GameInputControlInfo` | struct | [include/flashvm/game_input.h:37](../include/flashvm/game_input.h#L37) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
