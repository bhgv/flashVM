# dvm_sdl_input_retire

[English](dvm_sdl_input_retire.md) · [Урок](../SDL_INPUT.ru.md)

Окончательно отозвать публикацию.

## Синтаксис

```c
#include "input_sdl.h"
void dvm_sdl_input_retire(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

source заимствован, NULL допустим. Потокобезопасно с feed/reader. Удаляет очередь, пробуждает чтение, запрещает новые открытия данных. Не освобождает источник и не закрывает соединение.

## Пример (фрагмент цикла хоста)

```c
dvm_sdl_input_retire(source); /* then shutdown/join server */
```

[Полный пример](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
