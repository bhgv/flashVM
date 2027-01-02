# `styxrpc_message_lanes_next_delay`

[English](message_lanes_next_delay.md)

```c
#include <styxrpc/message_lanes.h>
int styxrpc_message_lanes_next_delay(const StyxRpcMessageLanes *lanes, uint64_t now_ms);
```

C SDK Linux, `StyxRpc::message_lanes`. После MORE от [step](message_lanes_step.ru.md)
единственный владелец получает миллисекунды до ближайшего будущего срока
возраста записи, повтора, замера RTT либо приглашения. Значения больше INT_MAX
ограничиваются INT_MAX. -1 означает бессрочное ожидание новой записи,
свободного места порта, входных данных или сигнала работника.
Уже обработанный срок не становится периодическим таймером. Перед ожиданием
нужно обслужить готовую работу до MORE. Для null или сбойного контроллера
результат -1; ошибку сообщает step. Вызов не выполняет I/O.

[Владелец DisVM](../../../disVM/runtime/terminal_launch/paired_lanes.c)
ждёт эти уведомления через eventfd, применяя конечные сроки только для
формирования непустого пакета или ожидающего срока контроллера.

[Регрессия](../tests/message_lanes_deadline.c) · [Исходник](../src/message_lanes.c)
