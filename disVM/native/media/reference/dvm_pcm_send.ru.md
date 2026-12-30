# dvm_pcm_send

[English](dvm_pcm_send.md) · [API](../REFERENCE.ru.md)

Передать байты на воспроизведение, сохраняя неполный кадр.

## Синтаксис

```c
#include "pcm.h"

int dvm_pcm_send(DvmPcmStream *stream, uint64_t offset, const void *bytes, size_t count,
    size_t *used, DvmPcmCancel cancel, void *state);
```

Библиотека: `disvm_pcm`.

## Контракт

stream: поток вывода; offset: следующая подтверждённая позиция; bytes: заимствованные count байт (NULL только для нуля); used: ненулевой результат; cancel/state: необязательное условие отмены и состояние. Результат 1 с used=count либо 0 с used=0. Принятые байты могут ещё быть в очереди. После ошибки драйвера или отмены после эффекта поток прекращается, поскольку эффект может быть частичным; закрыть/открыть, не повторять. Может ждать места в очереди; сериализовать, не блокировать владельца VM/UI.

## Фрагмент примера

```c
size_t used;
if (!dvm_pcm_send(s, 0, data, sizeof(data), &used, NULL, NULL)) return 1;
```

[Сборка и доступность](../README.ru.md) · [Рабочий пример](../TUTORIAL.ru.md)
