# channel.NOWAIT

[English](../en/channel.NOWAIT.md)

Выполнить одну попытку канальной операции с проверкой готовности.

## Синтаксис

```actionscript
channel.NOWAIT:Number = 1
```

## Контракт

Передайте флаг в необязательном аргументе режима. Для заполненного открытого локального канала отправка возвращает false, а чтение пустой очереди — undefined. Действуют обычные правила закрытия и ошибок порта. Для передачи значения undefined удобно обернуть его в объект.

## Доступность

Расширение FlashVM · локальные и парные каналы используют свои контракты

## Пример

```actionscript
var slot = channel.create(1);
trace(slot.send(42, channel.NOWAIT));
trace(slot.recv(channel.NOWAIT));
slot.close();
```

[Руководство](../../../flashVM/doc/AS_CHANNEL_OPTIONS.ru.md)
