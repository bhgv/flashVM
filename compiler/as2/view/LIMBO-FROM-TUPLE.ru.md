# Packet.fromTuple(items)

[English](LIMBO-FROM-TUPLE.md) · [Руководство](LIMBO-VALUES.ru.md) · [IdentifierValue](view.atg#L178) · [Генерация](emit_lim_types.inc)

## Синтаксис и параметры

```actionscript
Packet.fromTuple(items)
```

`Packet` — имя объявленного ADT, `items` — позиционное значение, например Array из типизированного ответа RPC. Операция один раз вычисляет аргумент и читает позиции с нуля в количестве полей декларации.

## Результат и время жизни

Возвращает новый Object с объявленными именами. Значения присваиваются неглубоко через обычное чтение индексов и запись свойств AS. Отсутствующая позиция даёт обычное значение undefined. У операции нет удалённого времени жизни или ожидания.

## Пример

```actionscript
var packet = Packet.fromTuple(proxy.carry(port));
```

[Парный пример с точными декларациями Limbo](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)
