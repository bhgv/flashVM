# dvm_sdl_input_admitted

[Русский](dvm_sdl_input_admitted.ru.md) · [Tutorial](../SDL_INPUT.md)

Observe live data admission.

## Syntax

```c
#include "input_sdl.h"
int dvm_sdl_input_admitted(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

source borrowed; returns nonzero for live data fid without terminal error, zero otherwise (including NULL). Thread-safe snapshot, not an access grant, not proof of focus; state may change immediately.

## Example (host lifecycle fragment)

```c
if (dvm_sdl_input_admitted(source)) { /* live fid */ }
```

[Full example](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
