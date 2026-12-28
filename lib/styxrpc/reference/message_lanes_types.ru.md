# `styxrpc_message_lanes_types`

[English](message_lanes_types.md)

```c
#include <styxrpc/message_lanes.h>

int styxrpc_message_lanes_types(StyxRpcMessageLanes *lanes,
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES], uint32_t lane_tag, uint32_t tcp_tag);
```

C SDK для Linux. Подключите `StyxRpc::message_lanes`.

Записывает две регистрации контроллера `lanes` в массив `types` вызывающего. Задайте различные ненулевые `lane_tag` и `tcp_tag`, свободные в данном направлении порта. Это теги схемы каналов и управления TCP. Результат 1 при успехе и 0 при ошибке аргументов. Добавьте регистрации в настройки обоих концов базового порта. Контроллер должен оставаться доступным до снятия колбэков. Для нескольких слотов добавьте [третью регистрацию](message_lanes_parallel.ru.md).

[Настройка каналов](../MESSAGE_LANES.ru.md) · [Пример с двумя процессами](../tests/message_lanes.c) · [Исходник](../src/message_lanes.c)
