# styxrpc_cell_graph

[English](cell_graph.md) · [Объявление](../include/styxrpc/named_cell.h) · [Реализация](../src/named_cell_wire.c)

Проверить полный кадр ненулевого классового снимка и заимствовать байты
графа.

```c
#include <styxrpc/named_cell.h>

int styxrpc_cell_graph(const void *frame, size_t size,
    uint64_t *serial, StyxRpcNamedField *graph);
```

| Аргумент | Назначение |
| --- | --- |
| `frame`, `size` | Заимствованный кадр с тегом и номером снимка. |
| `serial` | Необязательный выход для ненулевого номера. |
| `graph` | Необязательный выход для области FVMG внутри `frame`. |

Возвращает единицу при правильном теге, номере, длине FVMG и контрольной
сумме. Для null и неверного кадра возвращает ноль и сохраняет оба выхода.
Буфер `frame` должен жить до конца использования `graph->bytes`. Тело
графа и привязки классов проверяет принимающая VM. Функция не обращается
к Styx.

[Правила создания и записи](cell_create_typed_until.ru.md) · [Проверки SDK](../tests/named_authored_cell.inc)
