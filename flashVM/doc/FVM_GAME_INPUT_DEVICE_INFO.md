# fvm_game_input_device_info

[Русская версия](FVM_GAME_INPUT_DEVICE_INFO.ru.md) · [Overview](GAME_INPUT_HOST.md)

Copy device metadata using its stable connection token.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_device_info(FVM_Context *context, FVM_GameInputHandle handle, FVM_GameInputDeviceInfo *out);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L379) owned by the calling thread. handle is nonzero and belongs to this context. out is required with exact struct_size. Unlike index lookup, it cannot identify a different device when earlier indices disappear.

## Result and errors

OK; NOT_FOUND for stale token; INVALID_ARGUMENT for invalid output, zero token or context. Output unchanged on failure.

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
| `fvm_game_input_device_info` | function | [include/flashvm/game_input.h:98](../include/flashvm/game_input.h#L98) |
| `FVM_GameInputDeviceInfo` | struct | [include/flashvm/game_input.h:25](../include/flashvm/game_input.h#L25) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
