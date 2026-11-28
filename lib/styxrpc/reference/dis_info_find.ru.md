# styxrpc_dis_info_find

[English](dis_info_find.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/dis_interface.h#L109) · [Реализация](../protocol/dis_interface.c#L213)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_find(const StyxRpcDisInfo *info, const char *name,
    size_t length, StyxRpcDisSymbol *out);
```

Подключение `StyxRpc::rpc`.

## Параметры

`info` содержит области из проверенного блока. `name` указывает на имя UTF-8 длиной `length` байт, включая квалификацию ADT вроде `Entry.Initial`. Передайте доступный для записи `out`. Поиск учитывает регистр. При совпадении `out` получает вид записи, тип значения и области с именем, декларацией и значением.

## Результат и время жизни

Возвращает 1 при совпадении и 0 для отсутствующего имени или ошибочного входа. При 0 выход сохраняет значение. Буфер блока должен оставаться доступным. Нулевой тип значения обозначает символ без вычисленного скаляра.

Доступ к памяти выполняется без ввода-вывода и выделения. Не изменяйте буфер одновременно с вызовом.

## Пример

```c
StyxRpcDisSymbol symbol;
if (styxrpc_dis_info_find(&info, "Entry.Initial", sizeof("Entry.Initial") - 1, &symbol))
{
    /* Read the value using its explicit byte size and type. */
}
```

[См. также](dis_info_next.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
