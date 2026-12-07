# XMLSocket

[English](../en/XMLSocket.md)

Обменивается текстовыми TCP-сообщениями с нулевым разделителем. Стандартный обработчик приёма разбирает полное сообщение в объект XML для onXML.

## Синтаксис

```actionscript
XMLSocket()
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот API в SWF 5–8 при сборке с OS_PORTS. Допуск адресов и время жизни соединения определяет хост.

## Пример

Используйте тестовый сервер на порту 1801, обменивающийся записями с нулевым байтом в конце. Разрешите его для ролика в хосте. Null выбирает узел источника ролика.

```actionscript
var socket = new XMLSocket();
socket.onXML = function(message) { trace(message.firstChild.nodeName); };
socket.connect(null, 1801);
```

## См. также

[XMLSocket.connect](XMLSocket.connect.md) · [XMLSocket.send](XMLSocket.send.md) · [XMLSocket.close](XMLSocket.close.md) · [XML](XML.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html)
