# dvm_input_tree_serve

[English](dvm_input_tree_serve.md) · [DVI1](../INPUT.ru.md)

## Синтаксис

```c
#include "input_tree.h"
StyxRpcServer *dvm_input_tree_serve(DvmInputTree *tree, struct RemotePhy *phy);
```

CMake: disvm_input_tree (C99, hosted StyxRpc::serve).

## Контракт

tree заимствовано и должно жить до уничтожения сервера. phy — собственный соединённый транспорт, потребляется при любом результате. NULL при ошибке настройки, иначе собственный сервер. Только один сервер на дерево; вызов выполняет владелец, потом вызывает styxrpc_server_step. Чтение данных отложенное и отменяемое; open/close должны быть ограничены по времени.

## Пример

```c
StyxRpcServer *server = dvm_input_tree_serve(tree, phy);
if (!server) return 1;
while (styxrpc_server_step(server)) {}
styxrpc_server_destroy(server);
```

[Исполняемый пример](../tests/input_fixture.c) · [Header](../input_tree.h) · [Implementation](../input_tree.c)
