# styxrpc_module_ref_read_bytes_until

[English](module_ref_read_bytes_until.md)

[Ссылки на экспорт](module_refs.ru.md) · [Объявление](../include/styxrpc/module_ref.h#L61) · [Реализация](../src/variable_ref_client.c#L104)

Цель линковки `StyxRpc::launch`.

```c
#include <styxrpc/module_ref.h>

StyxRpcIoOutcome styxrpc_module_ref_read_bytes_until(StyxRpcVfsFile *file, unsigned kind,
    void *bytes, size_t capacity, size_t *used, StyxRpcVfsStop stop, void *state);
```


Прочитать целое значение с позиции ноль из точного `file`, открытого
через [open_remote](module_ref_open_remote.ru.md). Укажите `kind`
дескриптора, доступный для записи `bytes` ёмкостью `capacity` байт и
обязательный выход `used`. Для чисел нужен полный фиксированный размер.
Для строки достаточно буфера от трёх байт под тег и длину, если вся строка
помещается в один ответ. Буфер [размером с публикацию](module_ref_value_size.ru.md)
вмещает любую поддерживаемую строку. `stop` может
равняться NULL. В ожидании функция опрашивает `stop` с заимствованным
`state`.

`STYXRPC_IO_OK` выдаёт проверенные байты и фактическую длину.
Отсутствующий аргумент или малый буфер даёт `STYXRPC_IO_NOT_OPEN`.
Подтверждённый отказ, например при недостаточном буфере для текущей строки,
даёт `STYXRPC_IO_FAILED`. Открытый fid можно использовать для следующего чтения.
Прерванное удалённое чтение может
вернуть `STYXRPC_IO_CANCELLED`. Выходы меняются при успехе. Выполняйте
операции fid последовательно. Вызывающий владеет fid и закрывает его,
в том числе после отмены.

```c
unsigned char bytes[STYXRPC_MODULE_REF_STRING_SIZE];
size_t used;
StyxRpcIoOutcome status = styxrpc_module_ref_read_bytes_until(
    file, STYXRPC_MODULE_REF_STRING, bytes, sizeof(bytes), &used, NULL, NULL);
```

После успеха разберите тег и два байта длины перед чтением UTF-8.
[Пример с сокетом](../tests/module_ref_scalar.inc) проверяет чтение
двухбайтовой строки и nil.
