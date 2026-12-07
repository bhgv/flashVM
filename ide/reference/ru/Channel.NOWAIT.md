# Channel.NOWAIT

[English](../en/Channel.NOWAIT.md)

Выполнить одну попытку канальной операции с проверкой готовности.

## Синтаксис

```actionscript
Channel.NOWAIT:Number = 1
```

## Контракт

Передайте флаг в необязательном аргументе режима. Для заполненного открытого локального канала отправка возвращает false, а чтение пустой очереди — undefined. Действуют обычные правила закрытия и ошибок порта. Для передачи значения undefined удобно обернуть его в объект.

## Доступность

Расширение FlashVM · локальные и парные каналы используют свои контракты

## Пример

```actionscript
var slot = new Channel(1);
trace(slot.send(42, Channel.NOWAIT));
trace(slot.recv(Channel.NOWAIT));
slot.close();
```

[Руководство](../../../flashVM/doc/AS_CHANNEL_OPTIONS.ru.md)
