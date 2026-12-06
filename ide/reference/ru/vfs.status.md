# vfs.status

[English](../en/vfs.status.md)

Прочитать локальное состояние подключения или опросить один билет именованного запуска.

## Синтаксис

```actionscript
vfs.status():Object
vfs.status(token:Number):Number
```

## Параметры

- `token` — Необязательный положительный токен, возвращённый [launch](vfs.launch.md) в этой же привязке. Без него возвращается снимок сессии.

## Результат и ошибки

Без аргументов возвращает `{connected, channel}` без отправки запроса. `channel` равен `"open"` или `"closed"` по наблюдаемому локальному состоянию. С токеном статус `1` означает ожидание, `2` — успех, `3` — ошибку, `0` — неизвестный исход. Конечная квитанция сохраняется до [close](vfs.close.md). Неверный или закрытый токен вызывает ошибку аргумента.

## Доступность

Расширение FlashVM для AS1/AS2 с подключённой сессией Styx. Парная DesktopIDE использует для этой сессии DisVM.

## Пример

Подключённый ролик выводит `open`.

```actionscript
var current = vfs.status();
trace(current.channel);
```

[vfs.launch](vfs.launch.md) · [vfs.close](vfs.close.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_STATUS.ru.md) · [Реализация](../../../flashVM/src/styxrpc/session_launch.c)
