# dvm_sdl_input_bind

[Русский](dvm_sdl_input_bind.ru.md) · [Tutorial](../SDL_INPUT.md)

## Syntax

```c
#include "input_sdl.h"
int dvm_sdl_input_bind(DvmSdlInput *source, Uint32 window_id, unsigned width,
    unsigned height, int focused);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

Borrow `source` on the host owner. Select a nonzero SDL window ID, width and height in stage pixels (1–8388608 each), and initial focus 0 or 1. Four zero arguments detach. Changed ID or extent clears the queue, mapper and held state; a live healthy data fid receives RESET. Same ID and extent leave pending events, focus and holds unchanged: ongoing focus comes from SDL lifecycle events. Return 1 on success, 0 on invalid parameters, permanently retired source, synchronization error or terminal fault in a live fid. Does not wait for network I/O; takes the source mutex. Does not revive a retired publication.

## Example (host fragment)

```c
int ok = dvm_sdl_input_bind(source, id, 320, 160, 1);
/* Later: dvm_sdl_input_bind(source, 0, 0, 0, 0); */
```

[Full test](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
