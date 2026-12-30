# dvm_sdl_input_destroy

[English](dvm_sdl_input_destroy.md) · [Урок](../SDL_INPUT.ru.md)

Освободить собственный источник.

## Синтаксис

```c
#include "input_sdl.h"
void dvm_sdl_input_destroy(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

source потребляется, NULL допустим. Вызывающий обязан предварительно остановить feed/admitted, закрыть data fids, дождаться сервера/читателя и уничтожить заимствующие деревья. Не параллельно с использованием.

## Пример (фрагмент цикла хоста)

```c
dvm_input_tree_destroy(tree); /* server already joined */
dvm_sdl_input_destroy(source);
```

[Полный пример](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
