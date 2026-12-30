# dvm_pcm_recv

[English](dvm_pcm_recv.md) · [API](../REFERENCE.ru.md)

Захватить запрошенное число байт с сохранением неполных кадров.

## Синтаксис

```c
#include "pcm.h"

int dvm_pcm_recv(DvmPcmStream *stream, uint64_t offset, void *bytes, size_t capacity,
    size_t *used, DvmPcmCancel cancel, void *state);
```

Библиотека: `disvm_pcm`.

## Контракт

stream: открытый поток захвата; offset: следующая подтверждённая байтовая позиция с 0; bytes: буфер ёмкостью capacity байт (NULL только при capacity=0); used: ненулевой указатель результата; cancel/state: необязательные заимствованные условие отмены и аргумент. Результат 1 с used=capacity, иначе 0 с used=0; отказ при неверных позиции/направлении, переполнении, отмене/ошибке передачи. После ошибки драйвера или отмены после эффекта поток прекращается; не использовать частичный буфер. Может ждать, вызывать не у владельца UI/VM, сериализовать с close.

## Фрагмент примера

```c
unsigned char data[257];
size_t used;
if (!dvm_pcm_recv(s, 0, data, sizeof(data), &used, NULL, NULL)) return 1;
```

[Сборка и доступность](../README.ru.md) · [Рабочий пример](../TUTORIAL.ru.md)
