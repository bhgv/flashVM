# dvm_sdl_input_create_unbound

[Русский](dvm_sdl_input_create_unbound.ru.md) · [Tutorial](../SDL_INPUT.md)

## Syntax

```c
#include "input_sdl.h"
DvmSdlInput *dvm_sdl_input_create_unbound(unsigned contacts);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

Allocate a source before selecting any window. `contacts` is the permanent declared capacity (0–16 simultaneous touch contacts). Returns an owned source, NULL on invalid capacity or allocation/synchronization failure. Can be called before SDL video initialization; makes no SDL video calls. A data fid may open, but no event is accepted while unbound. Destroy only after the borrowing tree and readers stop.

## Example (host fragment)

```c
DvmSdlInput *source = dvm_sdl_input_create_unbound(2);
```

[Full test](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
