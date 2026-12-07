# System.security.loadPolicyFile

[English](../en/System.security.loadPolicyFile.md)

Регистрирует дополнительный адрес политики XMLSocket. Рабочий поток читает его позднее, если подходящему соединению с другим узлом нужно разрешение.

## Синтаксис

```actionscript
loadPolicyFile(url:String):Void
```

## Параметры

- `url` — Адрес xmlsocket:// службы политики на узле назначения. Её порт может отличаться от порта приложения.

## Результат и поведение

Сохраняет адрес для области вызывающего ролика. Переопределение хоста или главная политика определяют необходимость последующего запроса.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM предоставляет этот API политики XMLSocket в SWF 7–8. Для работы нужны сборка с сетью и поддерживаемый исходный контекст HTTP(S).

## Пример

Замените пример адресом своего разрешённого сервера политики и приложения. Политика должна разрешать источник ролика и порт приложения.

```actionscript
System.security.loadPolicyFile("xmlsocket://messages.example.test:1800");
var socket = new XMLSocket();
socket.onConnect = function(ok) { trace(ok); };
socket.connect("messages.example.test", 1801);
```

## См. также

[System.security](System.security.md) · [XMLSocket.connect](XMLSocket.connect.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_CONNECTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/System/security.html#loadPolicyFile%28%29)
