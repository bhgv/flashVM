# styxrpc_dis_metadata_unpack

[English](dis_metadata_unpack.md) · [Объявление](../include/styxrpc/dis_interface.h#L92) · [Реализация](../protocol/dis_metadata.c#L81) · [Формат](../DIS_INTERFACE.ru.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_metadata_unpack(const void *data, size_t size, StyxRpcDisBytes *out,
    size_t *fields);
```

Подключите `StyxRpc::rpc`.

## Параметры

`data` и `size` задают сжатый блок без завершающей секции образа. Выходы `out` и `fields` доступны для записи. Первые два слова ограничивают результат до выделения памяти. Функция сверяет контрольную сумму zlib, полное потребление ввода и точный распакованный размер.

## Результат и время жизни

Возвращает 1, собственный буфер и размер начальной таблицы имён. Оставшиеся байты содержат открытое описание, если оно есть. При 0 оба выхода сохраняют значения. Освободите через `free`. Проверьте каждую распакованную секцию перед использованием. Память ограничена, ввода-вывода нет.

## Пример

```c
StyxRpcDisBytes expanded;
size_t fields_length;
if (styxrpc_dis_metadata_unpack(block, block_size, &expanded, &fields_length))
{
    /* Check the sections before publishing them. */
    free((void *)expanded.data);
}
```

[См. также](dis_info_section.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
