# dvm_camera_tree_serve

[English](dvm_camera_tree_serve.md) · [Камера](../CAMERA.ru.md)

## Синтаксис

```c
#include "camera_tree.h"
StyxRpcServer *dvm_camera_tree_serve(DvmCameraTree *tree, struct RemotePhy *phy);
```

Цель CMake: disvm_camera_tree (C99, hosted StyxRpc::serve).

## Контракт

Связать неизменяемое дерево с соединённым авторизованным транспортом. tree заимствуется; владение phy передаётся при любом исходе, включая NULL tree и отказ сервера. Возвращается собственный StyxRpcServer либо NULL. Выполнять styxrpc_server_step у владельца; уничтожить сервер до дерева. Чтение данных отложенное и отменяемое, ctl обслуживается у владельца. Устройство не открывается до допуска fid данных на чтение. Нет указателей VM, новых сообщений или поиска сети.

## Пример

```c
StyxRpcServer *server = dvm_camera_tree_serve(tree, phy);
if (server) {
    while (styxrpc_server_step(server)) { }
    styxrpc_server_destroy(server);
}
dvm_camera_tree_destroy(tree);
```

[Полный работающий пример](../tests/camera_fixture.c) · [Заголовок](../camera_tree.h) · [Реализация](../camera_tree.c)
