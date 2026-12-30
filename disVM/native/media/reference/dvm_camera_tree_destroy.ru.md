# dvm_camera_tree_destroy

[English](dvm_camera_tree_destroy.md) · [Камера](../CAMERA.ru.md)

## Синтаксис

```c
#include "camera_tree.h"
void dvm_camera_tree_destroy(DvmCameraTree *tree);
```

Цель CMake: disvm_camera_tree (C99, hosted StyxRpc::serve).

## Контракт

Освободить собственное неизменяемое дерево после уничтожения всех заимствующих серверов. NULL допустим. Handle устройства, таблица драйвера и конфигурация здесь не освобождаются: сервер закрывает живые fid (включая отменённых worker) до уничтожения, state принадлежит вызывающему. Нельзя уничтожать дерево, пока сервер или отложенный callback его заимствуют. Результата нет; после возврата tree недействителен.

## Пример

```c
styxrpc_server_destroy(server);
dvm_camera_tree_destroy(tree);
```

[Полный работающий пример](../tests/camera_fixture.c) · [Заголовок](../camera_tree.h) · [Реализация](../camera_tree.c)
