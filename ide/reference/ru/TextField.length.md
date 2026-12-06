# TextField.length

[English](../en/TextField.length.md)

Читает длину обычного текста в единицах UTF-16. Символ за пределами базовой плоскости занимает две единицы.

## Синтаксис

```actionscript
field.length:Number
```

## Результат и ошибки

Свойство доступно для чтения. Используйте длину для границ `replaceText` и диапазонов форматирования. Для индексов в скалярах Unicode используйте `getScalarCount`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `4`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(field.length);
```

[TextField](TextField.md) · [TextField.getScalarCount](TextField.getScalarCount.md) · [TextField.replaceText](TextField.replaceText.md) · [String.scalarOffset](String.scalarOffset.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2078) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#length)
