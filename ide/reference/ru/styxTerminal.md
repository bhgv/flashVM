# styxTerminal

[English](../en/styxTerminal.md)

Обменивается кадрами терминала с явной длиной между парным SWF и приложением Limbo.

## Результат и ошибки

В каждом направлении есть место для одного кадра. [Send](styxTerminal.send.md) ставит выходной кадр в очередь, [recv](styxTerminal.recv.md) читает входной кадр и возвращает разрешение на передачу. Для однокадрового приложения с очередью событий владельца используйте [enableNotifications](styxTerminal.enableNotifications.md).

## Доступность

Расширение FlashVM для парного двунаправленного терминала. Входной и выходной каналы штатного приложения Limbo предоставляет UniBus.

[styxTerminal.bidir](styxTerminal.bidir.md) · [vfs](vfs.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_PLAYER.ru.md) · [Реализация](../../../flashVM/src/styxrpc/player_terminal.c)
