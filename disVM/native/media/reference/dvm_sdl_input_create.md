# dvm_sdl_input_create

[Русский](dvm_sdl_input_create.ru.md) · [Tutorial](../SDL_INPUT.md)

Allocate one focused input source.

## Syntax

```c
#include "input_sdl.h"
DvmSdlInput *dvm_sdl_input_create(Uint32 window_id, unsigned width, unsigned height,
    unsigned contacts, int focused);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

window_id: selected nonzero SDL window ID; width/height: stage 1–8388608 px; contacts: 0–16; focused: 0 or 1. Returns an owned source or NULL on invalid config/allocation/synchronization failure. No SDL video calls.

## Example (host lifecycle fragment)

```c
DvmSdlInput *source = dvm_sdl_input_create(id, 320, 160, 2, 1);
```

[Full example](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
