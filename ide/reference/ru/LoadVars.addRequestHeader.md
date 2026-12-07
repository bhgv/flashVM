# LoadVars.addRequestHeader

[English](../en/LoadVars.addRequestHeader.md)

Задаёт дополнительный заголовок исходящего запроса данных. Повторное присваивание тому же имени заменяет значение без учёта регистра.

## Синтаксис

```actionscript
addRequestHeader(header:Object, headerValue:String):Void
```

## Параметры

- `header` — Имя заголовка или массив чередующихся имён и значений. Заголовки транспорта формирует провайдер.
- `headerValue` — Значение для формы с одним именем. В форме с массивом значения берутся из массива.

## Результат и поведение

FlashVM отклоняет зарезервированные имена и управляющие символы при построении исходящих заголовков. Для дополнительных заголовков между источниками нужно разрешение получателя.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

```actionscript
var form = new LoadVars();
form.addRequestHeader("X-Example", "preview");
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#addRequestHeader%28%29)
