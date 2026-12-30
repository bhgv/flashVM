# dvm_pcm_tree_create

[English](dvm_pcm_tree_create.md) · [API](../REFERENCE.ru.md)

Создать неизменяемую публикацию устройства для выданного маунта.

## Синтаксис

```c
#include "pcm_tree.h"

DvmPcmTree *dvm_pcm_tree_create(const DvmPcmDriver *driver, void *state,
    unsigned directions, DvmPcmFormat format);
```

Библиотека: `disvm_pcm_tree`.

## Контракт

driver/state: заимствованные таблица и конфигурация; directions: ненулевая маска DVM_PCM_CAPTURE/PLAYBACK; format: точная геометрия S16LE. Возвращает публикацию во владение либо NULL при ошибке аргументов/памяти. Не открывает железо. Сохранять driver/state до уничтожения дерева. Без I/O и заданного гостевого пути.

## Фрагмент примера

```c
DvmPcmTree *tree = dvm_pcm_tree_create(driver, state, DVM_PCM_PLAYBACK,
    (DvmPcmFormat){48000, 2});
```

[Сборка и доступность](../README.ru.md) · [Рабочий пример](../TUTORIAL.ru.md)
