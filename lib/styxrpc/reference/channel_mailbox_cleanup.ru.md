# styxrpc_channel_mailbox_cleanup

[English](channel_mailbox_cleanup.md) · [Объявление](../include/styxrpc/channel_mailbox.h) · [Реализация](../src/channel_mailbox.c) · [Байтовые каналы](../../../flashVM/doc/STYX_RPC_BYTE_CHANNEL.ru.md)

```c
#include <styxrpc/channel_mailbox.h>
int styxrpc_channel_mailbox_cleanup(StyxRpcChannelMailbox *mailbox,
    void (*discard)(void *state, const void *bytes, size_t size),
    void (*finish)(void *state), void *state);
```

Подключите `StyxRpc::rpc`. Установите оба колбэка на действующую
очередь до её публикации. При успехе возвращается 1 и очередь получает
`state` во владение. При отсутствии очереди или колбэка, при отзыве или
повторной установке возвращается 0, а владельцем остаётся вызывающий.

После закрытия рабочих fid и отзыва ресурса `discard` получает каждый
непрочитанный элемент входящего FIFO по порядку, затем каждый элемент
исходящего FIFO. Буфер заимствован на время колбэка. `finish` получает
`state` один раз, в том числе для пустой очереди. Скопируйте байты,
которые нужны дальше, и освободите `state` в `finish`. Колбэки
выполняются вне мьютекса очереди в потоке отзыва ресурса. Блокирующую
работу передавайте отдельному потоку.

[Запускаемая проверка отзыва](../tests/channel_mailbox.c)
