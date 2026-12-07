# styxrpc_named_peer_local

[English](named_peer_local.md) · [Объявление](../include/styxrpc/named_peer.h) · [Реализация](../src/named_peer.c)

```c
StyxRpcNamedPeer *styxrpc_named_peer_local(StyxRpcNamedRegistry *registry,
    unsigned msize, unsigned timeout, unsigned tags);
```

Подключите `styxrpc/named_peer.h` и библиотеку `StyxRpc::serve`.
Передайте инициализированный реестр, действующий до закрытия службы.
`msize` задаёт запрашиваемый максимальный размер полного сообщения Styx
в байтах, `timeout` задаёт время подключения и обычного обмена в миллисекундах,
`tags` ограничивает число одновременных запросов клиента.

Функция запускает нативный диспетчер на частной паре Unix-сокетов и
подключает локального клиента. Она возвращает созданную службу во владение
либо `NULL` при ошибке. Заимствуйте клиента через `styxrpc_named_peer_client`.
Завершите его использование перед `styxrpc_named_peer_destroy`. Эта
функция останавливает диспетчер и закрывает его fid. Реестр затем освобождает
вызывающий.

[Проверяемый пример SDK](../tests/named_peer.c) · [Операции частного канала](private_channel.ru.md)
