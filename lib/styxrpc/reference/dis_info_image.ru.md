# styxrpc_dis_info_image

[English](dis_info_image.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/dis_interface.h#L76) · [Реализация](../protocol/dis_interface.c)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_image(const void *image, size_t size, StyxRpcDisInfo *out);
```

Подключение `StyxRpc::rpc`.

## Параметры

`image` — неизменяемый буфер образа, `size` — длина в байтах. `out` получает заимствованные области. Функция находит завершающий блок и проверяет его описание. Уже извлечённый блок можно проверить через `styxrpc_dis_info_parse`.

## Результат и время жизни

Возвращает 1 при наличии описания, 0 при отсутствии распознанного блока (в том числе при null или коротком входе) или −1 для ошибочного блока или отсутствующего `out` при наличии метаданных. Выход доступен при 1. Команды и сигнатуры образа отдельно проверяет загрузчик Dis.

Доступ к памяти выполняется без ввода-вывода и выделения. Не изменяйте буфер одновременно с вызовом.

## Пример

```c
StyxRpcDisInfo info;
StyxRpcDisSymbol constant;
if (styxrpc_dis_info_image(image, size, &info) == 1 &&
    styxrpc_dis_info_find(&info, "Step", 4, &constant))
{
    /* constant.value is a counted view of the exact text. */
}
```

[См. также](dis_info_parse.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
