# styxrpc_module_info_at_until

[English](module_info_at_until.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/module_client.h#L132) · [Реализация](../src/client_exports.inc#L223)

```c
#include <styxrpc/module_client.h>

StyxRpcStatus styxrpc_module_info_at_until(struct StyxFid *directory,
    StyxRpcDisBytes *out, StyxRpcModuleStop stop, void *state);
```

Подключение `StyxRpc::launch`.

## Параметры

`directory` — заимствованный неоткрытый fid опубликованного модуля. Удерживайте его и fid живого запроса до возврата. Передайте доступный для записи `out`. Для отмены из потока вызова передайте `stop` и его непрозрачный `state`. Вариант `NULL, NULL` использует сроки сессии.

## Результат и время жизни

`STYXRPC_OK` выдаёт собственную копию в `out` либо нулевую область, если дочерний узел недоступен при обходе. Освободите непустую копию через `free((void *)out.data)`. Ошибки формата, ввода-вывода или проверки дают `STYXRPC_INVALID`. Обнаруженная отмена даёт `STYXRPC_CANCELLED`. При ошибке `out` сохраняет значение. Временный fid освобождается при возврате или через отложенное завершение сессии.

Вызов может блокироваться при обмене Styx. Сохраняйте сессию до завершения операции. Для освобождения копии подключите `<stdlib.h>`.

## Пример

```c
StyxRpcDisBytes bytes = {0};
StyxRpcDisInfo info;
if (styxrpc_module_info_at_until(directory, &bytes, NULL, NULL) == STYXRPC_OK &&
    styxrpc_dis_info_parse(bytes.data, bytes.size, &info))
{
    /* Use info while bytes.data is alive. */
}
free((void *)bytes.data);
```

[См. также](module_info_file_until.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
