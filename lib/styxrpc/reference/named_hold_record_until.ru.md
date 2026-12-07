# styxrpc_named_hold_record_until

[English](named_hold_record_until.md) · [Объявление](../include/styxrpc/named_srecord.h) · [Реализация](../src/named_channel_client.c) · [Именованные каналы](named_channel.ru.md)

```c
#include <styxrpc/named_srecord.h>
StyxRpcIoOutcome styxrpc_named_hold_record_until(struct StyxClient *session,
    const void *frame, size_t size, StyxRpcVfsFile **lease,
    StyxRpcNamedStop stop, void *state);
```

Подключите `StyxRpc::launch`. Передайте подключённую `session` со службой
`/.channels`, полную проверенную S-запись в `frame` и её длину в байтах
вместе с заголовком в `size`. Предел поля `L` UniBus составляет 16 МиБ. Откройте аренду, пока читающий
fid или другой владелец удерживает нужные ячейки. Сервер удерживает
ячейки реестра из записи и объявленных дочерних записей.

При `STYXRPC_IO_OK` в `lease` записывается собственный fid. Держите
его открытым, пока байтовое представление или пересылаемая запись
зависит от ячеек. Освободите его через `styxrpc_vfs_close(*lease, 0)`.
Для экспортов модулей действует время жизни их владельца.

При ошибке и отмене `lease` сохраняется, а временный fid закрывается.
Служба отклоняет повреждённые записи и устаревшие ячейки. Вызов может
ждать ответы Styx. Необязательный `stop(state)` выполняется в вызывающем
потоке и возвращает ненулевое значение при отмене. NULL оставляет
блокирующее ожидание. Держите `state` живым до возврата. Из колбэка
нельзя повторно входить в сессию.

```c
StyxRpcVfsFile *hold = NULL;
if (styxrpc_named_hold_record_until(session, wire, length, &hold, NULL, NULL) == STYXRPC_IO_OK)
{
    styxrpc_vfs_close(reader, 0);
    /* Теперь полную запись можно переслать. */
    styxrpc_vfs_close(hold, 0);
}
```

[Запускаемый пример C и Limbo](../tests/flashvm/named_buffer_sdk.c)
