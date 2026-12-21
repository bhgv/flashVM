# styxrpc_server_pin_wake

[English](server_pin_wake.md) · [Объявление](../include/styxrpc/serve.h) · [Реализация](../src/serve_program_wait.inc)

```c
#include <styxrpc/serve.h>

struct StyxPhyWake *styxrpc_server_pin_wake(StyxRpcServer *server);
```

Подключите `StyxRpc::serve`. Вызывайте функцию в потоке-владельце заимствованного сервера. Функция возвращает дескриптор пробуждения транспорта. При отсутствии сервера или невозможности удержать транспорт она возвращает NULL. Рабочий поток может вызвать [styxphywake](../../styx/server/phy/server.h) после публикации данных или завершения. Сигнал прерывает ожидание транспорта, а обработка выполняется в потоке-владельце.

Держите дескриптор до окончания всех отправок сигнала и освободите его через [styxphywakefree](../../styx/server/phy/server.h). Дескриптор удерживает состояние готовности транспорта независимо от диспетчера сервера.

[Такт владельца](server_owner_step_for.ru.md) · [Вызов и пробуждение FlashVM](../../../flashVM/src/styxrpc/wire_wait.c)
