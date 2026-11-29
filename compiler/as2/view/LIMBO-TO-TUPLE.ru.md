# Packet.toTuple(record)

[English](LIMBO-TO-TUPLE.md) · [Руководство](LIMBO-VALUES.ru.md) · [IdentifierValue](view.atg#L203) · [Генерация](emit_lim_types.inc)

## Синтаксис и параметры

```actionscript
Packet.toTuple(record)
```

`Packet` — объявленный в этом исходнике ADT, `record` — значение с соответствующими именованными полями. Операция один раз вычисляет аргумент и читает поля в порядке декларации.

## Результат и время жизни

Возвращает новый Array. В позиции хранится значение соответствующего поля. При чтении свойства может вызваться геттер. Само преобразование неглубокое. Поддерживаемые значения проверяются и копируются при типизированном вызове или отправке. Обмена Styx здесь нет.

## Пример

```actionscript
var values = Packet.toTuple(packet);
```

[Парный пример с точными декларациями Limbo](../../../lib/styxrpc/tests/flashvm/limbo-types_calls.as)

Квалифицированный вариант `Caption.Text.toTuple(record)` берёт общие и вариантные поля по именам. Поле `tag` не входит в кортеж. [Pick](LIMBO-VALUES.ru.md#варианты-pick).
