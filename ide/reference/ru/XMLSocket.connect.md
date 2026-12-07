# XMLSocket.connect

[English](../en/XMLSocket.connect.md)

Запрашивает подключение сокета. Новый принятый запрос заменяет предыдущую попытку. Фактический результат сообщает onConnect.

## Синтаксис

```actionscript
connect(host:String, port:Number):Boolean
```

## Параметры

- `host` — Адрес узла назначения или null для узла ролика.
- `port` — Порт TCP. FlashVM отклоняет порты ниже 1024 до проверки политики.

## Результат и поведение

True означает начало подключения. Отказ политики или ошибка подключения могут прийти позже.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот API в SWF 5–8 при сборке с OS_PORTS. Допуск адресов и время жизни соединения определяет хост.

## Пример

Используйте тестовый сервер на порту 1801, обменивающийся записями с нулевым байтом в конце. Разрешите его для ролика в хосте. Null выбирает узел источника ролика.

```actionscript
var socket = new XMLSocket();
socket.onConnect = function(ok) { trace(ok); };
trace(socket.connect(null, 1801));
```

## См. также

[XMLSocket](XMLSocket.md) · [XMLSocket.send](XMLSocket.send.md) · [XMLSocket.close](XMLSocket.close.md) · [System](System.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLSocket.html#connect%28%29)
