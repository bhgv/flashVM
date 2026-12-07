# XMLSocket.close

[English](../en/XMLSocket.close.md)

Закрывает соединение или отменяет ожидающую попытку и отбрасывает её события из очереди.

## Синтаксис

```actionscript
close():Void
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот API в SWF 5–8 при сборке с OS_PORTS. Допуск адресов и время жизни соединения определяет хост.

## Пример

Используйте тестовый сервер на порту 1801, обменивающийся записями с нулевым байтом в конце. Разрешите его для ролика в хосте. Null выбирает узел источника ролика.

```actionscript
var socket = new XMLSocket();
socket.connect(null, 1801);
socket.close();
```

## См. также

[XMLSocket](XMLSocket.md) · [XMLSocket.connect](XMLSocket.connect.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html#close%28%29)
