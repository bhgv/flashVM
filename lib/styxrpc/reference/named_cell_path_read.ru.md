# styxrpc_named_cell_path_read

[English](named_cell_path_read.md) · [Объявление](../include/styxrpc/named_cell.h#L44) · [Реализация](../src/named_cell_wire.c#L86)

Разбирает корневой дескриптор, путь с десятичным приведением или типизированный путь.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_path_read(const void *frame, size_t size,
    StyxRpcCellPathKey *keys, size_t capacity, size_t *count);
```

| Аргумент | Назначение |
| --- | --- |
| `frame`, `size` | Заимствованный полный кадр тега 8 и его длина до 65 536 байт. |
| `keys` | Буфер ключей. Имена заимствуют байты кадра. NULL запрашивает только проверку и число ключей. |
| `capacity` | Число доступных элементов в `keys`. При NULL не используется. |
| `count` | Обязательный выход. Ноль для корня, 1–32 для пути. |

Возвращает 1 при успехе, 0 при неверных данных или нехватке места.
При ошибке выходы сохраняются. Жетон начинается с байта 1.
Числовая запись выдаёт `index`, строковые варианты выдают `name`.
Служба отдельно проверяет жетон, а вызывающий разрешает путь на
текущем значении.

```c
StyxRpcCellPathKey keys[STYXRPC_CELL_PATH_KEYS];
size_t depth;
if (styxrpc_named_cell_path_read(frame, length, keys, STYXRPC_CELL_PATH_KEYS, &depth) &&
    depth && keys[depth - 1].kind == STYXRPC_CELL_PATH_INDEX)
{
    uint32_t index = keys[depth - 1].index; /* Использовать числовую запись. */
    (void)index;
}
```

Функция входит в переносимую цель `StyxRpc::rpc`, работает без ввода-вывода
и выделения памяти. Допускаются параллельные вызовы с раздельными выходами.

[Запись дескриптора](named_cell_path_write.ru.md) · [Протокол](named_cell.ru.md) · [Тесты](../tests/named_cell.c)
