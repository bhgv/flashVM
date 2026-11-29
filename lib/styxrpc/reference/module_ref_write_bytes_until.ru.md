# styxrpc_module_ref_write_bytes_until

[English](module_ref_write_bytes_until.md)

[Ссылки на экспорт](module_refs.ru.md) · [Объявление](../include/styxrpc/module_ref.h#L65) · [Реализация](../src/variable_ref_client.c#L135)

Цель линковки `StyxRpc::launch`.

```c
#include <styxrpc/module_ref.h>

StyxRpcIoOutcome styxrpc_module_ref_write_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    const void *bytes, size_t size, StyxRpcVfsStop stop, void *state);
```


Заменить целое значение с позиции ноль. Используйте точный `file` с
правом записи и скалярный `kind` из
[открытия ссылки](module_ref_open_remote.ru.md). `bytes` заимствует
`size` байт до выхода из вызова. Необязательный `stop(state)`
опрашивается при записи.

Неверное значение даёт `STYXRPC_IO_NOT_OPEN` до передачи.
`STYXRPC_IO_OK` подтверждает запись всех байтов. Короткое
подтверждение считается отказом. Отмена до выполнения может дать
`STYXRPC_IO_CANCELLED`, потеря подтверждения — `STYXRPC_IO_UNCERTAIN`.
Перед повторной отправкой проверьте текущее значение. Выполняйте
операции заимствованного fid последовательно.

```c
const unsigned char nil_string[] = {6, 0, 0};
StyxRpcIoOutcome status = styxrpc_module_ref_write_bytes_until(
    file, STYXRPC_MODULE_REF_STRING, nil_string, sizeof(nil_string), NULL, NULL);
```

[Чтение](module_ref_read_bytes_until.ru.md) · [Пример с реальным сокетом](../tests/module_ref_scalar.inc)
