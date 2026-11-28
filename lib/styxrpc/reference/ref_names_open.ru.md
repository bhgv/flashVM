# styxrpc_ref_names_open

[English](ref_names_open.md) · [Объявление](../include/styxrpc/ref_names.h#L41) · [Метаданные ADT](../REF_NAMES.ru.md)

Начинает перебор с первой записи файла `.ref-names`.

## Синтаксис

```c
#include <styxrpc/ref_names.h>
int styxrpc_ref_names_open(StyxRpcRefNames file, StyxRpcRefNames *cursor);
```

`StyxRpc::rpc`

## Параметры и результат

`file` указывает на полный неизменяемый файл. В `cursor` записывается диапазон после маркера версии. Удерживайте `file.bytes` во время перебора. Функция возвращает 1 при успехе и 0 при неверном маркере, пустой таблице или недопустимой длине. При отказе `cursor` сохраняется.

Операция работает с локальными байтами без выделений памяти и сетевого ожидания. [Пример владельца C](../tests/ref_names.c) · [Клиент DisVM](../examples/disvm/live_stage_client.c)
