# dvm_sdl_input_feed_transformed

[Русский](dvm_sdl_input_feed_transformed.ru.md) · [Tutorial](../SDL_INPUT.md)

## Syntax

```c
#include "input_sdl.h"
int dvm_sdl_input_feed_transformed(DvmSdlInput *source, const SDL_Event *event,
    const DvmSdlInputTransform *transform);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

Borrow source, event and transform only during the call on the SDL event owner. Positive touch_width/height are the coordinate units spanning normalized touch; positive finite scale_x/y are stage pixels per event unit. offset_x/y are stage pixels at event zero. The mapping is x*scale_x+offset_x and likewise Y; coordinates must fit signed Q24.8. NULL transform only for non-coordinate events. Return 1 queued, 0 ignored, -1 terminal fault (invalid coordinates, overflow or withdrawn stream). Does not poll, call VM or perform network I/O; uses the source mutex. Use when SDL or the host already transformed the event.

## Example (host fragment)

```c
DvmSdlInputTransform map = {200, 100, 0.5, 2.0, 10.25, -3.75};
int status = dvm_sdl_input_feed_transformed(source, &event, &map);
```

[Full test](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
