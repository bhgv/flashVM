# styxrpc_module_ref_value_size

[English](module_ref_value_size.md)

[Ссылки на экспорт](module_refs.ru.md) · [Объявление](../include/styxrpc/module_ref.h#L47) · [Реализация](../protocol/module_ref.c#L54)

Цель линковки `StyxRpc::rpc`.

```c
#include <styxrpc/module_ref.h>

size_t styxrpc_module_ref_value_size(unsigned kind);
```


Вернуть минимальную ёмкость буфера целого чтения. Она же задаёт размер
публикации VFS. Передайте `STYXRPC_MODULE_REF_INT` (4 байта),
`STYXRPC_MODULE_REF_BIG` (8 байт) или `STYXRPC_MODULE_REF_STRING`
(1027 байт). Неизвестный вид даёт ноль. Вызов не выполняет ввод-вывод.
Запись строки может быть короче.

```c
size_t capacity = styxrpc_module_ref_value_size(STYXRPC_MODULE_REF_STRING);
if (capacity == STYXRPC_MODULE_REF_STRING_SIZE) {
    /* Использовать эту ёмкость для чтения строки с позиции ноль. */
}
```

[Чтение значения](module_ref_read_bytes_until.ru.md) · [Проверка байтов](module_ref_value_valid.ru.md)
