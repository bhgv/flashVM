# TextField.scroll

[English](../en/TextField.scroll.md)

Номер верхней видимой строки с единицы. В новом поле это строка 1.

## Синтаксис

```actionscript
field.scroll:Number
```

## Результат и ошибки

Конечное число усекается и ограничивается диапазоном от 1 до `maxscroll`. Изменение фактической позиции может вызвать `onScroller`. Перенесённые строки учитываются отдельно.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `2`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.scroll = 2;
trace(field.scroll);
```

[TextField](TextField.md) · [TextField.maxscroll](TextField.maxscroll.md) · [TextField.bottomScroll](TextField.bottomScroll.md) · [TextField.hscroll](TextField.hscroll.md) · [TextField.onScroller](TextField.onScroller.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2209) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#scroll)
