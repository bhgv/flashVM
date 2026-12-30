# dvm_sdl_input_admitted

[English](dvm_sdl_input_admitted.md) · [Урок](../SDL_INPUT.ru.md)

Наблюдать допуск данных.

## Синтаксис

```c
#include "input_sdl.h"
int dvm_sdl_input_admitted(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

source заимствован; ненулевой результат для живого data fid без терминальной ошибки, иначе ноль (в том числе NULL). Потокобезопасный снимок, не разрешение и не признак фокуса; может сразу измениться.

## Пример (фрагмент цикла хоста)

```c
if (dvm_sdl_input_admitted(source)) { /* live fid */ }
```

[Полный пример](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
