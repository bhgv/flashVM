# dvm_sdl_input_retire

[Русский](dvm_sdl_input_retire.ru.md) · [Tutorial](../SDL_INPUT.md)

Withdraw publication permanently.

## Syntax

```c
#include "input_sdl.h"
void dvm_sdl_input_retire(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

source borrowed, NULL accepted. Thread-safe with feed/reader. Discards queued records, wakes the reader, refuses future data opens. Does not free source or close the connection.

## Example (host lifecycle fragment)

```c
dvm_sdl_input_retire(source); /* then shutdown/join server */
```

[Full example](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
