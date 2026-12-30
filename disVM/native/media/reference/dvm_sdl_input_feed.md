# dvm_sdl_input_feed

[Русский](dvm_sdl_input_feed.ru.md) · [Tutorial](../SDL_INPUT.md)

Normalize one borrowed host event.

## Syntax

```c
#include "input_sdl.h"
int dvm_sdl_input_feed(DvmSdlInput *source, const SDL_Event *event, const DvmSdlInputView *view);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

Call from the existing event thread. source, event borrowed; view borrowed and required for pointer/touch positions, NULL for key/text/lifecycle. View dimensions are positive window/viewport units, x/y signed. Returns 1 queued, 0 ignored, -1 terminal stream error (including overflow). Does not poll, block on network I/O or call VM.

## Example (host lifecycle fragment)

```c
DvmSdlInputView view = {200, 100, 20, 10, 160, 80};
int status = dvm_sdl_input_feed(source, &event, &view);
```

[Full example](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
