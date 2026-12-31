# dvm_sdl_input_create_unbound

[English](dvm_sdl_input_create_unbound.md) · [Урок](../SDL_INPUT.ru.md)

## Синтаксис

```c
#include "input_sdl.h"
DvmSdlInput *dvm_sdl_input_create_unbound(unsigned contacts);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

Создать источник до выбора окна. `contacts` — неизменная заявленная ёмкость (0–16 одновременных касаний). Возвращает собственный источник или NULL при неверной ёмкости, ошибке памяти/синхронизации. Допускается до инициализации SDL video; не вызывает SDL video. Data-fid может открыться, но до привязки события не принимаются. Освобождать после остановки дерева и читателей.

## Пример (фрагмент хоста)

```c
DvmSdlInput *source = dvm_sdl_input_create_unbound(2);
```

[Полный тест](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
