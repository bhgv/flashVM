# dvm_pcm_valid

[English](dvm_pcm_valid.md) · [API](../REFERENCE.ru.md)

Проверить геометрию PCM перед открытием.

## Синтаксис

```c
#include "pcm.h"

int dvm_pcm_valid(DvmPcmFormat format);
```

Библиотека: `disvm_pcm`.

## Контракт

format: частота 8000–192000 Гц, каналы 1 или 2. Результат 1 при допустимом формате, иначе 0. Без I/O, выделения памяти, передачи владения и ожидания. Потокобезопасен при передаче значения.

## Фрагмент примера

```c
if (!dvm_pcm_valid((DvmPcmFormat){48000, 2})) return 1;
```

[Сборка и доступность](../README.ru.md) · [Рабочий пример](../TUTORIAL.ru.md)
