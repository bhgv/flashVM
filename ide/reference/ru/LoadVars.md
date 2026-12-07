# LoadVars

[English](../en/LoadVars.md)

Собирает именованные поля и обменивается данными формы в URL-кодировке. Объект также декодирует ответ и предоставляет поля напрямую.

## Синтаксис

```actionscript
LoadVars()
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

Для публичного метода decode используйте SWF 7 или 8.

```actionscript
var form = new LoadVars();
form.decode("message=Tea+and+milk");
trace(form.message); // Tea and milk
```

## См. также

[LoadVars.decode](LoadVars.decode.md) · [LoadVars.load](LoadVars.load.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html)
