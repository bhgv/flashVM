# vfs.status

[English](../en/vfs.status.md)

Прочитать локальное состояние подключения к Styx.

## Синтаксис

```actionscript
vfs.status():Object
```

## Параметры

Аргументов нет.

## Результат и ошибки

Возвращает локальный снимок `{connected, channel}` без сетевого запроса.
`connected` содержит булево значение, а `channel` — `"open"` или `"closed"`.
Состояние меняется, когда клиент обнаруживает обрыв соединения.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Подключённый ролик выводит `open`.

```actionscript
var current = vfs.status();
trace(current.channel);
```

[`vfs.call`](vfs.call.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_STATUS.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_status.c)
