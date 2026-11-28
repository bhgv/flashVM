# styxrpc_dis_info_section

[English](dis_info_section.md) · [Объявление](../include/styxrpc/dis_interface.h#L97) · [Реализация](../protocol/dis_metadata.c#L144) · [Формат](../DIS_INTERFACE.ru.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_info_section(const void *data, size_t size, StyxRpcDisBytes *out);
```

Подключите `StyxRpc::rpc`.

## Параметры

`data` — сжатый блок размером `size` байт без завершающей секции. Передайте доступный для записи `out`. Кодек распаковывает блок, проверяет описание и возвращает копию открытой части.

## Результат и время жизни

Возвращает 1 и собственные байты либо пустую область, если блок содержит только имена. При ошибке рамки, сжатия или описания возвращает 0 и не изменяет `out`. Освободите непустой результат через `free`. Ввода-вывода нет. Для целого образа используйте `styxrpc_dis_info_image`.

## Пример

```c
StyxRpcDisBytes bytes;
if (styxrpc_dis_info_section(packed, stored_size, &bytes))
{
    /* Use the optional description through the last borrowed view. */
    free((void *)bytes.data);
}
```

[См. также](dis_info_image.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
