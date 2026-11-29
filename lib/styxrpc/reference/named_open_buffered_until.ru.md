# styxrpc_named_open_buffered_until

[English](named_open_buffered_until.md) · [Объявление](../include/styxrpc/named_channel.h) · [Реализация](../src/named_channel_client.c) · [Протокол](named_channel.ru.md)

```c
#include "styxrpc/named_channel.h"

StyxRpcIoOutcome styxrpc_named_open_buffered_until(struct StyxClient *session,
    const char *path, unsigned slots, StyxRpcVfsFile **out,
    StyxRpcNamedStop stop, void *state);
```

Подключите хостовую цель `StyxRpc::launch`. Клиент регистрирует
одного участника в новом либо существующем именованном FIFO через
fid чтения и записи `/.channels`. Хостовый провайдер libstyxrpc
и провайдер парной DisVM принимают один запрос.

| Параметр | Условия |
| --- | --- |
| `session` | Заимствованный подключённый клиент Styx. Сохраняйте его, пока пользуетесь портом. |
| `path` | Заимствованный канонический абсолютный путь VFS короче 1024 байтов с начальной косой чертой. |
| `slots` | От 1 до `STYXRPC_NAMED_SLOTS` (8) полных сообщений. Все участники одного имени указывают одну ёмкость. |
| `out` | Указатель на выходной собственный fid. Записывается при успехе. |
| `stop` | Необязательный колбэк в вызывающем потоке. Ненулевое значение останавливает подключение. NULL оставляет обычное блокирующее ожидание. |
| `state` | Заимствованный до возврата аргумент `stop`. |

`STYXRPC_IO_OK` выдаёт один собственный fid. `STYXRPC_IO_NOT_OPEN`
означает неверные локальные параметры либо невозможность открыть
службу. После открытия отказ возможен, например, при другой
ёмкости или занятом пути. Ошибки транспорта и отмена действуют по
правилам [`styxrpc_named_open_until`](named_open_until.ru.md).
При отказе содержимое `out` сохраняется, временные fid освобождаются.
Колбэк отмены не должен обращаться к fid операции. Вызов может ждать
управляющие ответы Styx.

Используйте [`styxrpc_named_send_until`](named_send_until.ru.md) и
[`styxrpc_named_recv_until`](named_recv_until.ru.md) на полученном порту.
Сериализуйте операции на одном fid и закрывайте его через
[`styxrpc_vfs_close`](vfs_close.ru.md). Последний участник освобождает
непрочитанные кадры, их ячейки реестра и точную привязку имени.

```c
StyxRpcVfsFile *port = NULL;
if (styxrpc_named_open_buffered_until(session, "/jobs", 2, &port, NULL, NULL) == STYXRPC_IO_OK)
{
    /* Передавайте кадры. Второй участник тоже открывает два слота. */
    styxrpc_vfs_close(port, 0);
}
```

[Полный обмен между C и DisVM](../tests/flashvm/NAMED_BUFFER.ru.md)
