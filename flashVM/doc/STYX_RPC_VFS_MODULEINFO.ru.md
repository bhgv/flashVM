# vfs.moduleInfo(proxy)

[English](STYX_RPC_VFS_MODULEINFO.md) · [Реализация](../src/styxrpc/module_import.c#L232) · [Обзор](STYX_RPC_MODULE_INFO.ru.md)

## Синтаксис и параметры

```actionscript
vfs.moduleInfo(proxy)
```

`proxy` — действующий Object, полученный при [загрузке модуля](STYX_RPC_LIVE_DIS.ru.md). `os.moduleInfo(proxy)` — синоним. Операция читает описание из того каталога, который уже удерживает этот объект.

## Результат и ошибки

Возвращает новый Object с `name`, `source` и [symbol](STYX_RPC_INFO_SYMBOL.ru.md) либо `undefined`, если описание отсутствует. Неверное число аргументов, посторонний Object или выгруженный прокси дают ошибку аргументов. Повреждённый ответ или отмена чтения вызывают исключение моста.

## Время жизни и ожидание

Вызывайте у текущего владельца выполнения FlashVM. Операция Styx может ждать ответа. [Задача asinc](ASINC_VFS.ru.md) поддерживает отмену чтения. Удерживайте `proxy` до получения результата. Object со снимком можно сохранить после [unload](STYX_RPC_UNLOAD.ru.md).

## Пример

```actionscript
var info = vfs.moduleInfo(proxy);
```

[Декларация модуля из примера](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m) · [Полный пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md)
