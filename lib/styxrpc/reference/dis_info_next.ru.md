# styxrpc_dis_info_next

[English](dis_info_next.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/dis_interface.h#L104) · [Реализация](../protocol/dis_interface.c#L130)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_next(StyxRpcDisBytes *cursor, StyxRpcDisBytes source,
    StyxRpcDisSymbol *out);
```

Подключение `StyxRpc::rpc`.

## Параметры

Возьмите начальный `*cursor` из `info.members` проверенного описания. Передайте `info.source` из того же описания и доступный для записи `out`. Каждый успешный шаг продвигает курсор на одну запись в порядке её хранения.

## Результат и время жизни

Возвращает 1 для записи, 0 в конце и −1 для некорректного курсора, аргумента или записи. При 0 и −1 курсор и выход сохраняют прежние значения. Имя, декларация и значение заимствуют исходный буфер. Каждый параллельный обход использует свой курсор.

Доступ к памяти выполняется без ввода-вывода и выделения. Не изменяйте буфер одновременно с вызовом.

## Пример

```c
StyxRpcDisBytes cursor = info.members;
StyxRpcDisSymbol symbol;
while (styxrpc_dis_info_next(&cursor, info.source, &symbol) == 1)
{
    /* Consume symbol.name.data and symbol.name.size together. */
}
```

[См. также](dis_info_find.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
