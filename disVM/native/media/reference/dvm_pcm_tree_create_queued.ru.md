# dvm_pcm_tree_create_queued

[English](dvm_pcm_tree_create_queued.md) · [API](../REFERENCE.ru.md)

```c
#include "pcm_tree.h"
DvmPcmTree *dvm_pcm_tree_create_queued(const DvmPcmDriver *driver, void *state,
    unsigned directions, DvmPcmFormat format, const DvmPcmQueueDriver *queue);
```

Заимствует основной драйвер и state, точный format (8000–192000 Гц, один/два канала S16LE), directions (маска захвата/воспроизведения). Необязательная таблица queue требует все шесть callback и право воспроизведения; NULL сохраняет старое дерево. Возвращает собственное неизменяемое дерево либо NULL при неверном вводе/нехватке памяти. До открытия fid устройства не открываются. Таблицы/state живут дольше всех fid и дерева. Destroy после завершения сервера. Библиотека: disvm_pcm_tree (hosted SDK).

[Протокол](../PLAYBACK_QUEUE.ru.md) · [Test](../tests/queue.c)

[Declaration / Объявление](../pcm_tree.h#L31) · [Driver / Драйвер](../pcm_queue_driver.h) · [Implementation / Реализация](../pcm_tree.c)
