# `styxrpc_message_lanes_close`

[English](message_lanes_close.md)

```c
#include <styxrpc/message_lanes.h>

void styxrpc_message_lanes_close(StyxRpcMessageLanes *lanes);
```

C SDK для Linux. Подключите `StyxRpc::message_lanes`.

Освобождает собственный `lanes` после закрытия порта или снятия всех регистраций. Допускается `NULL`. До вызова завершите обращения к контроллеру и его колбэкам. Функция отменяет TCP-ввод-вывод, дожидается работников, удаляет записи очереди и очищает копию ключа сессии. Вызывайте вне работников и сохраняйте контекст уведомления до возврата.

[Настройка каналов](../MESSAGE_LANES.ru.md) · [Пример с двумя процессами](../tests/message_lanes.c) · [Исходник](../src/message_lanes.c)
