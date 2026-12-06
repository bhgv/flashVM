# TextField.hscroll

[English](../en/TextField.hscroll.md)

Горизонтальное смещение в пикселях. Ноль показывает левый край поля без прокрутки.

## Синтаксис

```actionscript
field.hscroll:Number
```

## Результат и ошибки

Конечное число усекается и ограничивается диапазоном от 0 до `maxhscroll`. Положительное смещение передвигает содержимое влево внутри поля. Фактическое изменение может вызвать `onScroller`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `5`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._width = 28;
field.text = "A label wider than its window";
field.hscroll = 5;
trace(field.hscroll);
```

[TextField](TextField.md) · [TextField.maxhscroll](TextField.maxhscroll.md) · [TextField.scroll](TextField.scroll.md) · [TextField.getCaretX](TextField.getCaretX.md) · [TextField.onScroller](TextField.onScroller.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2209) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#hscroll)
