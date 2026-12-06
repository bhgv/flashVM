# styxTerminal.enableNotifications

[English](../en/styxTerminal.enableNotifications.md)

Перевести однокадровый ролик на планирование из очереди событий владельца терминала.

## Синтаксис

```actionscript
styxTerminal.enableNotifications():Boolean
```

## Результат и ошибки

Возвращает `true` после включения уведомлений. `onTerminalEvent()` вызывается на старте и затем при входном кадре, новом разрешении отправки, оконном вводе, обновлении растра и работе планировщика. Отрицательный результат обработчика ждёт следующего события, ноль запрашивает следующий пакет работы, положительное значение задаёт задержку в миллисекундах. [Recv](styxTerminal.recv.md) возвращает разрешение на входной кадр.

## Доступность

Расширение FlashVM для парного двунаправленного терминала. Входной и выходной каналы штатного приложения Limbo предоставляет UniBus.

## Пример

В однокадровом парном ролике владелец ждёт события и выводит каждый принятый кадр.

```actionscript
_root.onTerminalEvent = function() {
    var frame = styxTerminal.recv(channel.NOWAIT);
    if (frame) {
        trace(frame);
    }
    return 0 - 1;
};
var enabled = styxTerminal.enableNotifications();
```

[styxTerminal](styxTerminal.md) · [styxTerminal.recv](styxTerminal.recv.md) · [Async.post](Async.post.md) · [Руководство по реализации](../../../flashVM/doc/STYX_RPC_PLAYER.ru.md) · [Реализация](../../../flashVM/src/styxrpc/player_terminal.c)
