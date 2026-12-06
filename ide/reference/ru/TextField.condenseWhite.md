# TextField.condenseWhite

[English](../en/TextField.condenseWhite.md)

Объединяет обычные пробельные символы при следующих присваиваниях `htmlText`. У новых полей false.

## Синтаксис

```actionscript
field.condenseWhite:Boolean
```

## Результат и ошибки

Укажите true перед записью разметки. В SWF 8 пробелы объединяются через границы тегов, а начальные пробелы строки удаляются. SWF 7 обрабатывает каждый текстовый узел отдельно. Явные переносы и сущности сохраняют смысл.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `Red blue`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.condenseWhite = true;
field.htmlText = "Red   blue";
trace(field.text);
```

[TextField](TextField.md) · [TextField.html](TextField.html.md) · [TextField.htmlText](TextField.htmlText.md) · [TextField.multiline](TextField.multiline.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2114) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#condenseWhite)
