# styxrpc_module_info_file_until

[English](module_info_file_until.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/module_client.h#L140) · [Реализация](../src/image_info.c#L65)

```c
#include <styxrpc/module_client.h>

StyxRpcStatus styxrpc_module_info_file_until(StyxRpcVfsFile *file,
    StyxRpcDisBytes *out, StyxRpcModuleStop stop, void *state);
```

Подключение `StyxRpc::launch`.

## Параметры

`file` — открытый для чтения образ Dis или файл `.module-info` в VFS Styx. Сохраните его байты и длину во время вызова. Передайте доступный для записи `out` и при необходимости `stop` и `state`, как в варианте для каталога. Смещения чтения вычисляются по размеру из stat.

## Результат и время жизни

`STYXRPC_OK` даёт собственную копию для `free` либо нулевую область если файл не содержит распознанное описание. Неподходящий файл, ошибка чтения, повреждённые данные или нехватка памяти дают `STYXRPC_INVALID`. Обнаруженная отмена даёт `STYXRPC_CANCELLED`. При сбое `out` сохраняет значение. Функция заимствует файл. После отмены освободите его до других операций.

Вызов может блокироваться при обмене Styx. Сохраняйте сессию до завершения операции. Для освобождения копии подключите `<stdlib.h>`.

## Пример

```c
StyxRpcDisBytes bytes = {0};
StyxRpcStatus result = styxrpc_module_info_file_until(file, &bytes, NULL, NULL);
if (result == STYXRPC_OK && bytes.size)
{
    /* Use the owned description bytes. */
}
free((void *)bytes.data);
```

[См. также](module_info_at_until.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
