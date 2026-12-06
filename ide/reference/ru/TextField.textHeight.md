# TextField.textHeight

[English](../en/TextField.textHeight.md)

Читает измеренную высоту текста после раскладки в пикселях. Учитывает видимые строки и межстрочные расстояния.

## Синтаксис

```actionscript
field.textHeight:Number
```

## Результат и ошибки

Свойство доступно для чтения. Высота учитывает весь размещённый текст независимо от прокрутки. Размер внешней области задаёт `_height`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(!!field.textHeight);
```

[TextField](TextField.md) · [TextField._height](TextField._height.md) · [TextField.textWidth](TextField.textWidth.md) · [TextField.maxscroll](TextField.maxscroll.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2096) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#textHeight)
