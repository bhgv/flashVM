# styxrpc_dis_metadata_pack

[English](dis_metadata_pack.md) · [Объявление](../include/styxrpc/dis_interface.h#L87) · [Реализация](../protocol/dis_metadata.c#L41) · [Формат](../DIS_INTERFACE.ru.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_metadata_pack(StyxRpcDisBytes fields, StyxRpcDisBytes info,
    StyxRpcDisBytes *out);
```

Подключите `StyxRpc::rpc`.

## Параметры

Передайте необязательную проверенную таблицу имён через `fields` (до 32768 байт) и необязательное описание через `info` (до 262144 байт). Хотя бы одна область должна быть непустой. Передайте доступный для записи `out`. Вход остаётся у вызывающего. Кодек пишет две распакованные длины и один поток zlib.

## Результат и время жизни

Возвращает 1 и собственный сжатый буфер при успехе или 0 без изменения `out` при неверной длине, указателе, сбое выделения или сжатия. Освободите буфер через `free`. Записывающий образ отдельно дописывает сохранённый размер и завершающий маркер. Кодек сжимает и проверяет рамку. Содержимое проверяют его создатель и декодер. Ввода-вывода нет.

## Пример

```c
StyxRpcDisBytes packed = {0};
if (styxrpc_dis_metadata_pack(fields, description, &packed))
{
    /* Store packed followed by its length and the footer. */
    free((void *)packed.data);
}
```

[См. также](dis_metadata_unpack.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
