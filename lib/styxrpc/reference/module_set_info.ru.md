# styxrpc_module_set_info

[English](module_set_info.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/module.h#L69) · [Реализация](../src/module.c#L283)

```c
#include <styxrpc/module.h>

StyxRpcStatus styxrpc_module_set_info(StyxRpcModule *module, StyxRpcDisBytes info);
```

Подключение `StyxRpc::serve`.

## Параметры

`module` — собственный модуль, созданный `styxrpc_module_create`. Укажите в `info.data` и `info.size` полный блок описания без завершающих байтов контейнера. Нулевой размер убирает прежнее описание. Декларация должна соответствовать настроенным методам и типам.

## Результат и время жизни

`STYXRPC_OK` копирует корректный блок или убирает старый. `STYXRPC_INVALID` сохраняет старые данные при ошибке аргумента, повреждении блока или нехватке памяти. После успеха непустой блок доступен как `.module-info` с режимом `0444`. Входные байты принадлежат вызывающему и могут быть освобождены сразу. Используйте только до запуска сервера, при отсутствии параллельного диспетчера и открытых fid. Копия освобождается при `styxrpc_module_destroy`.

## Пример

```c
StyxRpcDisBytes info = {description_bytes, description_size};
if (styxrpc_module_set_info(module, info) != STYXRPC_OK)
{
    /* Do not start the service with a refused description. */
}
```

[См. также](module_info_at_until.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
