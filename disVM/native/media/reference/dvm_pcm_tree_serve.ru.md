# dvm_pcm_tree_serve

[English](dvm_pcm_tree_serve.md) · [API](../REFERENCE.ru.md)

Обслужить обычные аудиофайлы через выданное соединение.

## Синтаксис

```c
#include "pcm_tree.h"

StyxRpcServer *dvm_pcm_tree_serve(DvmPcmTree *tree, struct RemotePhy *phy);
```

Библиотека: `disvm_pcm_tree`.

## Контракт

tree: живое заимствованное дерево; phy: подключённый RemotePhy во владении, поглощается при успехе/отказе. Возвращает обычный сервер во владение либо NULL; включает отложенную отмену только для audio. Вызвать у владельца, step/destroy там же. Сохранять дерево до уничтожения сервера, включая рабочие потоки/fid. Без listener и согласования новых прав.

## Фрагмент примера

```c
StyxRpcServer *server = dvm_pcm_tree_serve(tree, phy);
if (server) {
    while (styxrpc_server_step(server)) { }
    styxrpc_server_destroy(server);
}
```

[Сборка и доступность](../README.ru.md) · [Рабочий пример](../TUTORIAL.ru.md)
