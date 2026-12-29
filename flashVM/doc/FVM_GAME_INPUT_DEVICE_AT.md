# fvm_game_input_device_at

[Русская версия](FVM_GAME_INPUT_DEVICE_AT.ru.md) · [Overview](GAME_INPUT_HOST.md)

Copy the device at a current enumeration index.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_device_at(FVM_Context *context, unsigned int index, FVM_GameInputDeviceInfo *out);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L379) owned by the calling thread. index is zero-based among currently connected devices. out is required with struct_size=sizeof(*out). Contains token, id/name and control_count; it contains no pointer into the VM.

## Result and errors

OK; NOT_FOUND for missing index or unavailable provider; INVALID_ARGUMENT for invalid output or context. Output unchanged on failure.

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
| `fvm_game_input_device_at` | function | [include/flashvm/game_input.h:92](../include/flashvm/game_input.h#L92) |
| `FVM_GameInputDeviceInfo` | struct | [include/flashvm/game_input.h:24](../include/flashvm/game_input.h#L24) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
