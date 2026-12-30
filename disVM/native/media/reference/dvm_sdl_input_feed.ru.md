# dvm_sdl_input_feed

[English](dvm_sdl_input_feed.md) · [Урок](../SDL_INPUT.ru.md)

Нормализовать одно заимствованное событие.

## Синтаксис

```c
#include "input_sdl.h"
int dvm_sdl_input_feed(DvmSdlInput *source, const SDL_Event *event, const DvmSdlInputView *view);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

Вызывайте из существующего потока событий. source, event заимствованы; view заимствован и обязателен для координат мыши/касания, NULL для key/text/lifecycle. Размеры окна/viewport положительны, x/y знаковые. Результат 1 — помещено, 0 — проигнорировано, -1 — терминальная ошибка (включая переполнение). Без опроса SDL, ожидания сети или вызовов VM.

## Пример (фрагмент цикла хоста)

```c
DvmSdlInputView view = {200, 100, 20, 10, 160, 80};
int status = dvm_sdl_input_feed(source, &event, &view);
```

[Полный пример](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
