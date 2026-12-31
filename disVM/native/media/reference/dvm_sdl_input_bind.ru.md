# dvm_sdl_input_bind

[English](dvm_sdl_input_bind.md) · [Урок](../SDL_INPUT.ru.md)

## Синтаксис

```c
#include "input_sdl.h"
int dvm_sdl_input_bind(DvmSdlInput *source, Uint32 window_id, unsigned width,
    unsigned height, int focused);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

Заимствовать `source` в потоке владельца хоста. Выбрать ненулевой ID SDL-окна, ширину/высоту в пикселях сцены (1–8388608 каждая), начальный фокус 0 или 1. Четыре нулевых аргумента отвязывают. Смена ID или размера очищает очередь, mapper и удержания; живой исправный data-fid получает RESET. Та же привязка сохраняет очередь, фокус и удержания: текущий фокус определяют lifecycle-события SDL. 1 при успехе, 0 при неверных параметрах, окончательном отзыве, ошибке синхронизации или терминальной ошибке живого fid. Берёт mutex, не ожидает сетевой I/O. Не оживляет отозванную публикацию.

## Пример (фрагмент хоста)

```c
int ok = dvm_sdl_input_bind(source, id, 320, 160, 1);
/* Later: dvm_sdl_input_bind(source, 0, 0, 0, 0); */
```

[Полный тест](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
