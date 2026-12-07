# NetConnection.addHeader

[English](../en/NetConnection.addHeader.md)

Задаёт заголовок следующих HTTP-пакетов AMF0 этого соединения. Сохранённое значение копируется для пакета.

## Синтаксис

```actionscript
addHeader(name:String, [mustUnderstand:Boolean], [value:Object]):Void
```

## Параметры

- `name` — Имя заголовка пакета. Совпадающее имя заменяется без учёта регистра.
- `mustUnderstand` — Необязательный признак обязательной обработки заголовка получателем. По умолчанию true.
- `value` — Значение AMF0, по умолчанию null.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот заголовок в профиле HTTP AMF0 в SWF 6–8.

## Пример

```actionscript
var connection = new NetConnection();
connection.addHeader("Application", false, "example");
```

## См. также

[NetConnection.call](NetConnection.call.md) · [NetConnection.connect](NetConnection.connect.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_NET_REMOTING.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/NetConnection.html#addHeader%28%29)
