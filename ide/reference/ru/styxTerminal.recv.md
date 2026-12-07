# styxTerminal.recv

[English](../en/styxTerminal.recv.md)

Прочитать очередной кадр терминала с явной длиной и освободить приёмный слот.

## Синтаксис

```actionscript
styxTerminal.recv([flags:Number = 0]):String
```

## Параметры

- `flags` — Опустите флаг, передайте `0` или [NOWAIT](Channel.NOWAIT.md). Терминал немедленно проверяет один локальный слот.

## Результат и ошибки

Возвращает полученную строку `fvd1` или `undefined` при пустом слоте. Успешное чтение возвращает разрешение на следующий входной кадр. Неверные флаги и ошибка преобразования дают ошибку. Вызов выполняется у владельца ролика.

## Доступность

Расширение FlashVM для парного двунаправленного терминала. Входной и выходной каналы штатного приложения Limbo предоставляет UniBus.

## Пример

Вызывайте из обработчика события терминала или кадра при подключённом приложении Limbo.

```actionscript
var frame = styxTerminal.recv(Channel.NOWAIT);
if (frame) {
    trace(frame);
}
```

[styxTerminal.send](styxTerminal.send.md) · [styxTerminal.enableNotifications](styxTerminal.enableNotifications.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_PLAYER.ru.md) · [Реализация](../../../flashVM/src/styxrpc/player_terminal.c)
