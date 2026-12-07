# LoadVars.toString

[English](../en/LoadVars.toString.md)

Сериализует перечисляемые поля данных в URL-кодировке. Результат можно использовать как тело запроса или строку параметров.

## Синтаксис

```actionscript
toString():String
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

```actionscript
var form = new LoadVars();
form.message = "Tea and milk";
trace(form.toString());
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.decode](LoadVars.decode.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#toString%28%29)
