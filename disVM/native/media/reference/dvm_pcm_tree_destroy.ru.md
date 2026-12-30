# dvm_pcm_tree_destroy

[English](dvm_pcm_tree_destroy.md) · [API](../REFERENCE.ru.md)

Освободить неизменяемую публикацию после закрытия сервера.

## Синтаксис

```c
#include "pcm_tree.h"

void dvm_pcm_tree_destroy(DvmPcmTree *tree);
```

Библиотека: `disvm_pcm_tree`.

## Контракт

tree: публикация во владении или NULL. Без результата или I/O устройства, освобождаются метаданные. Вызывать после закрытия всех заимствующих серверов/fid/рабочих потоков. Не освобождает driver/state.

## Фрагмент примера

```c
dvm_pcm_tree_destroy(tree);
```

[Сборка и доступность](../README.ru.md) · [Рабочий пример](../TUTORIAL.ru.md)
