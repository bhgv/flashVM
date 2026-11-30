# styxrpc_named_carrier_class

[English](named_carrier_class.md) · [Заголовок](../include/styxrpc/named_srecord.h) · [Реализация](../src/named_srecord.c) · [Именованная служба](named_channel.ru.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
int styxrpc_named_carrier_class(const void *frame, size_t size);
```

Проверяет полную именованную S-запись размером до 8192 байтов во вложенном профиле. Буфер остаётся у вызывающего и должен оставаться неизменным до возврата. Возвращает 0 для неверного кадра или жетона, 1 для кадра без передачи аренд и 2 для кадра, который следует зарезервировать у владельца. Вызов выполняется без I/O.
