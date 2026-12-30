# dvm_sdl_input_destroy

[Русский](dvm_sdl_input_destroy.ru.md) · [Tutorial](../SDL_INPUT.md)

Free an owned source.

## Syntax

```c
#include "input_sdl.h"
void dvm_sdl_input_destroy(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

source consumed, NULL accepted. Caller must already stop all feed/admitted calls, close data fids, join server/reader and destroy borrowing trees. Not concurrent with any use.

## Example (host lifecycle fragment)

```c
dvm_input_tree_destroy(tree); /* server already joined */
dvm_sdl_input_destroy(source);
```

[Full example](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
