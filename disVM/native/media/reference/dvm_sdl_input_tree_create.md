# dvm_sdl_input_tree_create

[Русский](dvm_sdl_input_tree_create.ru.md) · [Tutorial](../SDL_INPUT.md)

Publish the existing DVI1 files.

## Syntax

```c
#include "input_sdl.h"
DvmInputTree *dvm_sdl_input_tree_create(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Parameters, result and ownership

source: borrowed until tree destruction. Returns an owned read-only input/inputctl tree with the exact configured contact count, or NULL. Only one data fid per source; stop server before destroying tree.

## Example (host lifecycle fragment)

```c
DvmInputTree *tree = dvm_sdl_input_tree_create(source);
```

[Full example](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
