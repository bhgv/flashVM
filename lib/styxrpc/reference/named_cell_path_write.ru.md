# styxrpc_named_cell_path_write

[English](named_cell_path_write.md) · [Объявление](../include/styxrpc/named_cell.h#L53) · [Реализация](../src/named_cell_wire.c#L156)

Кодирует заимствованный жетон и типизированные ключи в именованную ссылку.

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_path_write(const void *token, const StyxRpcCellPathKey *keys,
    size_t count, void *frame, size_t capacity, size_t *size);
```

| Аргумент | Назначение |
| --- | --- |
| `token` | Заимствованный жетон из 24 байтов. |
| `keys`, `count` | Заимствованные ключи, до 32. Ноль кодирует корень и допускает NULL для ключей. |
| `frame`, `capacity` | Отдельный буфер и его вместимость в байтах. NULL с нулевой вместимостью вычисляет размер кадра. |
| `size` | Обязательный выход длины полного дескриптора. |

При успешном кодировании или вычислении длины возвращает 1. При неверном
аргументе, неизвестном типе ключа, выходе индекса из диапазона или
нехватке места возвращает 0 и сохраняет буфер и длину. Имя может занимать
0–65 535 байт при общем пределе дескриптора в 65 536 байт. При передаче
служба проверяет, что жетон действующий.

```c
const StyxRpcCellPathKey keys[] = {
    {STYXRPC_CELL_PATH_NAME, 0, {(const unsigned char *)"items", 5}},
    {STYXRPC_CELL_PATH_INDEX, 2, {NULL, 0}}
};
unsigned char descriptor[64];
size_t length;
int ok = styxrpc_named_cell_path_write(token, keys, 2,
    descriptor, sizeof(descriptor), &length);
```

Функция входит в переносимую цель `StyxRpc::rpc`, работает без ввода-вывода
и выделения памяти. Допускаются параллельные вызовы с раздельными выходами.

[Чтение дескриптора](named_cell_path_read.ru.md) · [Протокол](named_cell.ru.md) · [Тесты](../tests/named_cell.c)
