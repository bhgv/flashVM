# styxrpc_module_ref_names_at_until

[English](module_ref_names_at_until.md) · [Объявление](../include/styxrpc/module_client.h#L123) · [Метаданные ADT](../REF_NAMES.ru.md)

Читает и сверяет имена полей ADT из удерживаемого каталога модуля.

## Синтаксис

```c
#include <styxrpc/module_client.h>
StyxRpcStatus styxrpc_module_ref_names_at_until(struct StyxFid *directory,
    StyxRpcRefNames *out, StyxRpcModuleStop stop, void *state);
```

`StyxRpc::launch`

## Параметры и результат

`directory` — заимствованный неоткрытый fid модуля. При `STYXRPC_OK` в `out` записывается проверенный файл или пустое представление, если обход файла отклонён. Непустой `out->bytes` нужно освободить через `free((void *)out->bytes)`. Необязательный `stop(state)` опрашивается в вызывающем потоке. Функция синхронно обходит, открывает, читает и закрывает собственные fid. Результат `STYXRPC_CANCELLED` означает остановку, а `STYXRPC_INVALID` — неверный дескриптор, отказ чтения, недостаток памяти или повреждение присутствующего файла. Ошибка сохраняет `out`.

Для связанных вызовов используйте тот же удерживаемый каталог. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
