# TextField.maxscroll

[English](../en/TextField.maxscroll.md)

Читает максимальный допустимый номер верхней видимой строки. Нумерация начинается с 1.

## Синтаксис

```actionscript
field.maxscroll:Number
```

## Результат и ошибки

Свойство доступно для чтения. Рассчитывается по числу строк после раскладки и вместимости видимой области. Если прокрутка не нужна, возвращается 1.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `3`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.scroll = field.maxscroll;
trace(field.scroll);
```

[TextField](TextField.md) · [TextField.scroll](TextField.scroll.md) · [TextField.bottomScroll](TextField.bottomScroll.md) · [TextField.multiline](TextField.multiline.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1019) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#maxscroll)
