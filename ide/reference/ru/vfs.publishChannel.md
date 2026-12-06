# vfs.publishChannel

[English](../en/vfs.publishChannel.md)

Зарезервированный интерфейс для приёма новых соединений Styx.

## Синтаксис

```actionscript
vfs.publishChannel(address:String, callback:Function):Void
```

## Параметры

- `address` — Непустая строка без NUL.
- `callback` — Объект предполагаемого обработчика подключения. Текущая проверка учитывает его тип.

## Результат и ошибки

Текущая реализация проверяет аргументы и возвращает `undefined`. Приём соединения и вызов обработчика пока зарезервированы. Для публикации обычного узла с обработчиком в действующей сессии используйте [newNode](vfs.newNode.md).

## Доступность

Имя расширения FlashVM доступно с 0.1990. Старое имя `publishchan` выполняет ту же проверку аргументов.

[Руководство по реализации](../../../flashVM/doc/STYX_RPC_PUBLISHCHAN.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_channel.c)
