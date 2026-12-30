# dvm_input_tree_destroy

[English](dvm_input_tree_destroy.md) · [DVI1](../INPUT.ru.md)

## Синтаксис

```c
#include "input_tree.h"
void dvm_input_tree_destroy(DvmInputTree *tree);
```

CMake: disvm_input_tree (C99, hosted StyxRpc::serve).

## Контракт

tree — собственное дерево либо NULL. Только после уничтожения сервера и завершения всех отложенных запросов. Освобождает память дерева, не освобождает заимствованные driver/state. Не блокируется; повтор с прежним ненулевым указателем запрещён.

## Пример

```c
styxrpc_server_destroy(server);
dvm_input_tree_destroy(tree);
```

[Исполняемый пример](../tests/input_fixture.c) · [Header](../input_tree.h) · [Implementation](../input_tree.c)
