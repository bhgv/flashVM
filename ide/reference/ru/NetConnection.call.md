# NetConnection.call

[English](../en/NetConnection.call.md)

Ставит команду AMF0 в очередь. HTTP отправляет пакет шлюзу, постоянная сессия RTMP посылает вызов приложению.

## Синтаксис

```actionscript
call(remoteMethod:String, resultObject:Object, [...arguments]):Void
```

## Параметры

- `remoteMethod` — Имя команды, предоставленной сервисом.
- `resultObject` — Объект с onResult и onStatus или null для вызова без обработчиков.
- `arguments` — Необязательные позиционные значения AMF0, фиксируемые для запроса.

## Результат и поведение

Ответы доставляются на потоке владельца ролика. Замена или закрытие соединения отбрасывает очереди и поздние ответы прежнего адреса.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет локальное воспроизведение, AMF0 по HTTP/HTTPS и постоянную сессию RTMP при наличии провайдеров. Плеер в связке с DisVM использует службы своего хоста.

## Пример

Используйте локальный тестовый AMF0-сервис с командой Example.echo и разрешением ролику обращаться к шлюзу.

```actionscript
var connection = new NetConnection();
connection.connect("http://127.0.0.1:8080/gateway");
var responder = new Object();
responder.onResult = function(value) { trace(value); };
responder.onStatus = function(error) { trace(error); };
connection.call("Example.echo", responder, "hello");
```

## См. также

[NetConnection](NetConnection.md) · [NetConnection.connect](NetConnection.connect.md) · [NetConnection.close](NetConnection.close.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_REMOTING.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#call%28%29)
