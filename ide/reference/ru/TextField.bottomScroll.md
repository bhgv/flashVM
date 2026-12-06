# TextField.bottomScroll

[English](../en/TextField.bottomScroll.md)

Читает номер с единицы последней полностью помещающейся видимой строки при текущей прокрутке.

## Синтаксис

```actionscript
field.bottomScroll:Number
```

## Результат и ошибки

Свойство доступно для чтения. Учитывается как минимум верхняя строка даже в очень маленькой области. Нумерация идёт по строкам раскладки, включая перенесённые и пустые.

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
trace(field.bottomScroll);
```

[TextField](TextField.md) · [TextField.scroll](TextField.scroll.md) · [TextField.maxscroll](TextField.maxscroll.md) · [TextField.getViewLineCapacity](TextField.getViewLineCapacity.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1019) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#bottomScroll)
