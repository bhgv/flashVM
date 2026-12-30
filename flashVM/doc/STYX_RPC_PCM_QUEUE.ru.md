# Явная управляемая парная PCM-очередь

[English](STYX_RPC_PCM_QUEUE.md) · [Индекс API](API_INDEX.ru.md) · [Устройство DQP1](../../disVM/native/media/PLAYBACK_QUEUE.ru.md) · [Урок](../../disVM/native/media/QUEUE_TUTORIAL.ru.md)

Используйте этот C89 API хоста, когда DisVM выдал один путь управляемого
воспроизведения. Адаптер открывает точный RDWR fid, проверяет его собственный
формат и вместимость, преобразует native S16 в little endian. До 4096 байт
на отправку (1024 стерео или 2048 моно кадров семплов). При заполнении
отказ без накопления даже одного байта. Команды подтверждаются и проверяются
новым статусом. Неопределённый эффект прекращает точный fid без
переоткрытия и локального fallback. Статус измеряет очередь устройства,
не ЦАП и не [асинхронную транспортную очередь](STYX_RPC_PCM_ASYNC.ru.md).

Только сериализованный I/O worker хоста; вызовы могут ждать сеть.
Автоматического подключения микшера AS/SWF пока нет. Это отдельная
возможность существующей VFS DisVM, не второй нативный API устройств.

[Асинхронный командный worker](STYX_RPC_PCM_QUEUE_WORKER.ru.md): операции без сетевого ожидания у владельца.

- [open](FVM_STYXRPC_PCM_QUEUE_OPEN.ru.md)
- [status](FVM_STYXRPC_PCM_QUEUE_STATUS.ru.md)
- [send](FVM_STYXRPC_PCM_QUEUE_SEND.ru.md)
- [pause](FVM_STYXRPC_PCM_QUEUE_PAUSE.ru.md)
- [clear](FVM_STYXRPC_PCM_QUEUE_CLEAR.ru.md)
- [close](FVM_STYXRPC_PCM_QUEUE_CLOSE.ru.md)

В исполняемом [wire-тесте](../../disVM/native/media/tests/queue.c) показаны
все функции. Сборка с соответствующим hosted SDK StyxRpc и
`FVM_ENABLE_STYXRPC=ON`.
