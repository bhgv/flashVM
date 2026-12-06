# TextField.maxhscroll

[English](../en/TextField.maxhscroll.md)

Читает наибольшее горизонтальное смещение прокрутки в пикселях.

## Синтаксис

```actionscript
field.maxhscroll:Number
```

## Результат и ошибки

Свойство доступно для чтения. Вычисляется округлением вверх переполнения по ширине полезной области. Без переполнения равен 0. Переносы, ширина или формат могут изменить предел.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._width = 28;
field.text = "A label wider than its window";
trace(!!field.maxhscroll);
```

[TextField](TextField.md) · [TextField.hscroll](TextField.hscroll.md) · [TextField.textWidth](TextField.textWidth.md) · [TextField.wordWrap](TextField.wordWrap.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1019) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#maxhscroll)
