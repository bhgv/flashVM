# styxrpc_dis_info_parse

[English](dis_info_parse.md) · [Обзор](../DIS_INTERFACE.ru.md) · [Объявление](../include/styxrpc/dis_interface.h#L75) · [Реализация](../protocol/dis_interface.c#L176)

```c
#include <styxrpc/dis_interface.h>

int styxrpc_dis_info_parse(const void *bytes, size_t size, StyxRpcDisInfo *out);
```

Подключение `StyxRpc::rpc`.

## Параметры

`bytes` — полный блок описания, например копия `.module-info`. Передайте его точную длину в байтах как `size` и доступный для записи `out`. Завершающий блок `DISMETA1` входит в контейнер образа и расположен за пределами описания.

## Результат и время жизни

Возвращает 1 при успехе и 0 при ошибке аргументов или формата. При успехе `out` заимствует области с именем модуля, открытой декларацией и курсором индекса. При 0 он сохраняет прежнее значение.

Доступ к памяти выполняется без ввода-вывода и выделения. Не изменяйте буфер одновременно с вызовом.

## Пример

```c
StyxRpcDisInfo info;
if (styxrpc_dis_info_parse(bytes.data, bytes.size, &info))
{
    /* Inspect info before releasing bytes.data. */
}
```

[См. также](dis_info_find.ru.md) · [Запускаемый пример](../examples/disvm/embedded-interface/README.ru.md)
