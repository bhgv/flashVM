# styxrpc_dis_info_image

[English](dis_info_image.md) · [Объявление](../include/styxrpc/dis_interface.h#L82) · [Реализация](../protocol/dis_metadata.c#L171) · [Формат](../DIS_INTERFACE.ru.md)

```c
#include <styxrpc/dis_interface.h>
#include <stdlib.h>

int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisBytes *out);
```

Подключите `StyxRpc::rpc`.

## Параметры

`image` — читаемый буфер образа. `size` — точное число байтов, `out` доступен для записи. Перед выдачей копии завершающая секция проверяется, распаковывается и разбирается.

## Результат и время жизни

Возвращает 1 и собственные байты для `free`, 0 и пустую область при отсутствии декларации или −1 при повреждении, ошибке выходного аргумента или выделения памяти. При отказе `out` сохраняется. Образ можно освободить после возврата. Вызов использует ограниченную память, без ввода-вывода и исполнения. Перед поиском проверьте копию через `styxrpc_dis_info_parse`.

## Пример

```c
StyxRpcDisBytes bytes = {0};
StyxRpcDisInfo info;
if (styxrpc_dis_info_image(image, size, &bytes) == 1 &&
    styxrpc_dis_info_parse(bytes.data, bytes.size, &info))
{
    /* Use the borrowed name, declaration and symbol index here. */
}
free((void *)bytes.data);
```

[См. также](dis_info_parse.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
