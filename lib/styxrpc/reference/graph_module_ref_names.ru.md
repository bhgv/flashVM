# styxrpc_graph_module_ref_names

[English](graph_module_ref_names.md) · [Объявление](../include/styxrpc/graph_module.h#L59) · [Метаданные ADT](../REF_NAMES.ru.md)

Присоединяет неизменяемую карту полей к графовому или канальному C-провайдеру.

## Синтаксис

```c
#include <styxrpc/graph_module.h>
StyxRpcStatus styxrpc_graph_module_ref_names(StyxRpcGraphModule *module,
    StyxRpcRefNames file);
```

`StyxRpc::serve`

## Параметры и результат

`module` — инициализированный графовый модуль или член `graph` инициализированного канального модуля. Вызовите до запуска диспетчера. `file` передаёт полный диапазон метаданных, заимствованный до уничтожения сервера, или пустой диапазон для снятия публикации при настройке. `STYXRPC_OK` устанавливает представление, `STYXRPC_INVALID` сохраняет прежнее. Код с графовыми или канальными структурами нужно пересобрать с новым заголовком SDK.

Настройка выполняется у владельца до обслуживания запросов. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
