# dvm_input_tree_create

[English](dvm_input_tree_create.md) · [DVI1](../INPUT.ru.md)

## Синтаксис

```c
#include "input_tree.h"
DvmInputTree *dvm_input_tree_create(const DvmInputDriver *driver, void *state, unsigned contacts);
```

CMake: disvm_input_tree (C99, hosted StyxRpc::serve).

## Контракт

Все три callbacks driver обязательны. state заимствован до destroy, NULL допустим по контракту driver. contacts — точное число одновременных касаний 0–16. Возвращает собственное дерево либо NULL при неверных параметрах/нехватке памяти. Не открывает устройство, не выполняет I/O.

## Пример

```c
DvmInputTree *tree = dvm_input_tree_create(&driver, state, 2);
if (!tree) return 1;
```

[Исполняемый пример](../tests/input_fixture.c) · [Header](../input_tree.h) · [Implementation](../input_tree.c)
