# LoadVars.decode

[English](../en/LoadVars.decode.md)

Разбирает URL-кодированные пары имя/значение прямо в объект. Плюс обозначает пробел, процентные последовательности кодируют байты.

## Синтаксис

```actionscript
decode(queryString:String):Void
```

## Параметры

- `queryString` — Кодированные поля через &, без пути URL перед ними.

## Результат и поведение

Декодирование обновляет именованные свойства. Значения из входных данных поступают строками.

## Доступность

- Классический Flash Player 7–8 в диапазоне справочника AVM1.
- FlashVM открывает публичный decode в SWF 7–8. Он работает локально в обоих плеерах.

## Пример

```actionscript
var form = new LoadVars();
form.decode("title=Tea+and+milk&count=2");
trace(form.title); // Tea and milk
trace(form.count); // 2
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.toString](LoadVars.toString.md) · [LoadVars.load](LoadVars.load.md) · [escape](escape.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#decode%28%29)
