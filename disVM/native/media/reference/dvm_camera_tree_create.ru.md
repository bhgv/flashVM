# dvm_camera_tree_create

[English](dvm_camera_tree_create.md) · [Камера](../CAMERA.ru.md)

## Синтаксис

```c
#include "camera_tree.h"
DvmCameraTree *dvm_camera_tree_create(const DvmCameraDriver *driver, void *state,
    unsigned width, unsigned height);
```

Цель CMake: disvm_camera_tree (C99, hosted StyxRpc::serve).

## Контракт

Создать неизменяемую публикацию до открытия устройства. driver предоставляет обязательные open/recv/close; state заимствуется как конфигурация драйвера, допускается NULL при поддержке драйвером. width и height — точные размеры в пикселях (1–1920 каждый), без округления. Драйвер получает размеры при Topen файла данных и отклоняет несовпадающие. recv получает заранее выделенный плотный RGBA8-буфер width×height×4 байт и callback отмены; требуется заполнить целый кадр либо отказать. close вызывается после завершения всех отложенных операций c handle. Возвращается собственное дерево либо NULL при неверных аргументах/нехватке памяти. Таблица и state живут дольше дерева и всех серверов. Здесь нет I/O, допуска устройства или изменения прав.

## Пример

```c
DvmCameraTree *tree = dvm_camera_tree_create(&driver, state, 640, 480);
if (!tree) return 1;
```

[Полный работающий пример](../tests/camera_fixture.c) · [Заголовок](../camera_tree.h) · [Реализация](../camera_tree.c)
