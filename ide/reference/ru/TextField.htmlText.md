# TextField.htmlText

[English](../en/TextField.htmlText.md)

Читает или заменяет содержимое поля с разметкой Flash. Перед записью разметки укажите `html = true`.

## Синтаксис

```actionscript
field.htmlText:String
```

## Результат и ошибки

FlashVM поддерживает шрифты, размеры, цвета, полужирное, курсив, подчёркивание, абзацы, переносы, распространённые сущности и другие элементы из руководства. Отрисовка зависит от доступных шрифтов. Без режима HTML текст хранится буквально. CSS, встроенные изображения и точная сериализация старого Flash пока вне текущей реализации.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `Ready & set`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.htmlText = "<font color='#346799'>Ready</font> &amp; set";
trace(field.text);
```

[TextField](TextField.md) · [TextField.html](TextField.html.md) · [TextField.condenseWhite](TextField.condenseWhite.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [TextField.text](TextField.text.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_html.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#htmlText)
