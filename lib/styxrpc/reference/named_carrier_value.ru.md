# styxrpc_named_carrier_value

[English](named_carrier_value.md) · [Именованные кадры](named_channel.ru.md) · [Объявление](../include/styxrpc/named_cell.h) · [Реализация](../src/named_structured_wire.c)

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_carrier_value(const void *frame, size_t size);
```

Заимствует `frame` на время вызова и проверяет `size` байтов одного типизированного сообщения. Длина составляет от 1 до `STYXRPC_NAMED_CARRIER_MAX` (8192) байтов. Возвращает 1 для допустимой оболочки скаляра или значения, точной ссылки на экспорт (тег 9) и структурированного графа, все вложения которого являются такими ссылками (тег 11). Возвращает 0 при ошибке формата или ссылке из реестра именованных ячеек. Функция проверяет синтаксис и границы без ввода-вывода и выделений памяти. Открывающая VM проверяет область сессии, права, Qid и данные разобранного графа.

```c
if (styxrpc_named_carrier_value(frame, size))
{
    /* Отправьте эти байты как array of byte по типизированному каналу. */
}
```

[Типизированный канал байтов](../../../flashVM/doc/STYX_RPC_BYTE_CHANNEL.ru.md)
