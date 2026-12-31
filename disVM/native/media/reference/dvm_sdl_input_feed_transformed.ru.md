# dvm_sdl_input_feed_transformed

[English](dvm_sdl_input_feed_transformed.md) · [Урок](../SDL_INPUT.ru.md)

## Синтаксис

```c
#include "input_sdl.h"
int dvm_sdl_input_feed_transformed(DvmSdlInput *source, const SDL_Event *event,
    const DvmSdlInputTransform *transform);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

Заимствовать источник, событие и transform только на время вызова в потоке SDL. Положительные touch_width/height задают единицы нормализованных касаний; положительные конечные scale_x/y — пиксели сцены на единицу события. offset_x/y — начало в пикселях сцены. Преобразование x*scale_x+offset_x, аналогично Y; координаты должны помещаться в знаковый Q24.8. NULL transform только для событий без координат. 1 помещено в очередь, 0 игнорируется, -1 терминальная ошибка (координаты, переполнение или отзыв). Не опрашивает SDL, не вызывает VM и сетевой I/O; использует mutex источника. Применяется, когда SDL или хост уже преобразовал событие.

## Пример (фрагмент хоста)

```c
DvmSdlInputTransform map = {200, 100, 0.5, 2.0, 10.25, -3.75};
int status = dvm_sdl_input_feed_transformed(source, &event, &map);
```

[Полный тест](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
