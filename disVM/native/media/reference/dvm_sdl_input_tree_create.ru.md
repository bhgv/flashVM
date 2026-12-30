# dvm_sdl_input_tree_create

[English](dvm_sdl_input_tree_create.md) · [Урок](../SDL_INPUT.ru.md)

Опубликовать существующие файлы DVI1.

## Синтаксис

```c
#include "input_sdl.h"
DvmInputTree *dvm_sdl_input_tree_create(DvmSdlInput *source);
```

CMake: `disvm_input_sdl`, C99, DVM_MEDIA_HOSTED + DVM_MEDIA_SDL2.

## Параметры, результат и владение

source: заимствован до уничтожения дерева. Возвращает собственное read-only дерево input/inputctl с точным объявленным числом касаний либо NULL. Один data fid на источник; завершите сервер до уничтожения дерева.

## Пример (фрагмент цикла хоста)

```c
DvmInputTree *tree = dvm_sdl_input_tree_create(source);
```

[Полный пример](../tests/input_sdl.c) · [Header](../input_sdl.h) · [Implementation](../input_sdl.c)
