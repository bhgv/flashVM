# fvm_game_input_attach

[Русская версия](FVM_GAME_INPUT_ATTACH.ru.md) · [Overview](GAME_INPUT_HOST.md)

Register one connection and copy its immutable descriptors and initial values.

## Syntax

```c
#include "flashvm/game_input.h"

FVM_Result fvm_game_input_attach(FVM_Context *context, const char *id, const char *name,
    unsigned int count, const FVM_GameInputControlInfo *controls, FVM_GameInputHandle *handle);
```

## Arguments

context: live [FVM_Context](../src/core/runtime.hpp#L379) owned by the calling thread. id and name are valid readable NUL-terminated UTF-8 strings, respectively up to 63 and 127 bytes excluding NUL; id nonempty and unique among live devices. name may be empty. count is 0–64; controls points to count records with exact struct_size (may be NULL when count=0). Each control has a unique nonempty id of at most 63 bytes, finite minimum ≤ value ≤ maximum. handle is a required output written only on success. A new token is allocated in connection order.

## Result and errors

OK; UNSUPPORTED without an enabled provider; OUT_OF_MEMORY at 16 devices or token exhaustion; INVALID_ARGUMENT for malformed descriptors/IDs. The registry remains unchanged on error.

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
| `fvm_game_input_attach` | function | [include/flashvm/game_input.h:66](../include/flashvm/game_input.h#L66) |
| `FVM_GameInputControlInfo` | struct | [include/flashvm/game_input.h:37](../include/flashvm/game_input.h#L37) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
