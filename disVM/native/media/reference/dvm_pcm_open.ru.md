# dvm_pcm_open

[English](dvm_pcm_open.md) · [API](../REFERENCE.ru.md)

Создать однонаправленный байтовый поток.

## Синтаксис

```c
#include "pcm.h"

DvmPcmStream *dvm_pcm_open(const DvmPcmDriver *driver, void *state,
    unsigned direction, DvmPcmFormat format);
```

Библиотека: `disvm_pcm`.

## Контракт

driver: ненулевая заимствованная таблица; state: необязательная заимствованная конфигурация устройства; direction: DVM_PCM_CAPTURE или DVM_PCM_PLAYBACK (не оба); format: точный S16LE с чередованием каналов. Возвращает поток во владение либо NULL при неверных аргументах, нехватке памяти, недоступном устройстве или отказе формата. Открывает синхронно у вызывающего, без параметра отмены. Таблица/state живут дольше потока; операции одного потока сериализовать.

## Фрагмент примера

```c
DvmPcmStream *s = dvm_pcm_open(driver, state, DVM_PCM_CAPTURE,
    (DvmPcmFormat){48000, 2});
if (!s) return 1;
dvm_pcm_close(s);
```

[Сборка и доступность](../README.ru.md) · [Рабочий пример](../TUTORIAL.ru.md)
