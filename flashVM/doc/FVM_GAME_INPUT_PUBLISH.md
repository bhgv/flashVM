# fvm_game_input_publish

[Русская версия](FVM_GAME_INPUT_PUBLISH.ru.md) · [Overview](GAME_INPUT_HOST.md)

Publish a complete coherent device sample without entering guest execution. This function publishes an already sampled snapshot immediately, without time scheduling. Use [offer](FVM_GAME_INPUT_OFFER.md) for rate-limited raw input.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_publish(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int count, const double *values);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L380) owned by the calling thread. handle identifies this connection. count must equal the registered count; values points to that many doubles (NULL allowed when count=0). Each must be within its finite inclusive descriptor interval. No clipping, allocation or retained pointer.

## Result and errors

OK; NOT_FOUND for stale token; UNSUPPORTED for a connected but unusable token; INVALID_ARGUMENT for incorrect length, invalid context or values including NaN/infinity. Entire previous sample is preserved on failure.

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
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `fvm_game_input_publish` | function | [include/flashvm/game_input.h:116](../include/flashvm/game_input.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
