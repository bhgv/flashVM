# XMLSocket.send

[English](../en/XMLSocket.send.md)

Преобразует значение в текст и ставит в очередь одну запись с нулевым байтом в конце. Отправляйте после успешного onConnect.

## Синтаксис

```actionscript
send(data:Object):Void
```

## Параметры

- `data` — Значение, преобразуемое в текст. Передавайте полный XML, если получатель разбирает сообщения.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот API в SWF 5–8 при сборке с OS_PORTS. Допуск адресов и время жизни соединения определяет хост.

## Пример

Используйте тестовый сервер на порту 1801, обменивающийся записями с нулевым байтом в конце. Разрешите его для ролика в хосте. Null выбирает узел источника ролика.

```actionscript
var socket = new XMLSocket();
socket.onConnect = function(ok) { if (ok) { socket.send("<hello/>"); } };
socket.connect(null, 1801);
```

## См. также

[XMLSocket](XMLSocket.md) · [XMLSocket.connect](XMLSocket.connect.md) · [XMLSocket.close](XMLSocket.close.md) · [XMLNode.toString](XMLNode.toString.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html#send%28%29)
