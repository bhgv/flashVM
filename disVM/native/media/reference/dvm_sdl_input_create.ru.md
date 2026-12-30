# dvm_sdl_input_create

[English](dvm_sdl_input_create.md) · [Урок](../SDL_INPUT.ru.md)

Создать один источник ввода.

## Синтаксис

```c
#include "input_sdl.h"
DvmSdlInput *dvm_sdl_input_create(Uint32 window_id, unsigned width, unsigned height,
    unsigned contacts, int focused);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

window_id: ненулевой ID выбранного окна SDL; width/height: 1–8388608 пикселей сцены; contacts: 0–16; focused: 0 или 1. Возвращает собственный источник или NULL при ошибке параметров/памяти/синхронизации. Без вызовов SDL video.

## Пример (фрагмент цикла хоста)

```c
DvmSdlInput *source = dvm_sdl_input_create(id, 320, 160, 2, 1);
```

[Полный пример](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
