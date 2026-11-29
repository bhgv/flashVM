# styxrpc_named_cell_ref_write

[English](named_cell_ref_write.md) · [Объявление](../include/styxrpc/named_cell.h#L70) · [Реализация](../src/named_cell_wire.c#L266)

Кодирует дескриптор от корня ячейки. Префиксы длин записываются старшим
байтом вперёд.

Типизированный кодек сохраняет различие числовых и строковых ключей. [`styxrpc_named_cell_path_write`](named_cell_path_write.ru.md)

```c
#include <styxrpc/named_cell.h>

int styxrpc_named_cell_ref_write(const void *token, const StyxRpcNamedField *keys,
    size_t count, void *frame, size_t capacity, size_t *size);
```

| Аргумент | Назначение |
| --- | --- |
| `token` | Заимствованный жетон из 24 байт. |
| `keys` | Заимствованные срезы ключей. Для нулевого count допустим NULL. |
| `count` | 0 для корневой ссылки, 1–32 для пути. |
| `frame` | Отдельный записываемый буфер, неперекрывающий входы. |
| `capacity` | Размер буфера frame в байтах. |
| `size` | Длина полного выданного кадра в байтах. |

Возвращает 1 и записывает `frame` и `size`. Негодная длина, аргумент,
глубина или слишком маленький буфер дают 0, выходы сохраняются.
Предельная длина кадра 65 536 байт, отдельного ключа 65 535 байт.
Пустой ключ допустим. Функция копирует байты и сохраняет владельцев
входов. Для передачи используйте живой жетон текущей сессии.

```c
const StyxRpcNamedField keys[] = {{(const unsigned char *)"items", 5},
    {(const unsigned char *)"2", 1}};
unsigned char descriptor[64];
size_t length;
int ok = styxrpc_named_cell_ref_write(token, keys, 2, descriptor, sizeof(descriptor), &length);
```

Доступна в переносимом `StyxRpc::rpc`. Без I/O и выделения памяти. Вызовы с отдельными выходными буферами могут выполняться параллельно.

[Протокол](named_cell.ru.md) · [Исполняемая проверка](../tests/named_cell.c)
