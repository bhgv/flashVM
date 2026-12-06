# TextField.autoSize

[English](../en/TextField.autoSize.md)

Автоматически подгоняет рамку поля под содержимое. У нового динамического поля режим `none`.

## Синтаксис

```actionscript
field.autoSize:Object
```

## Результат и ошибки

Укажите `left`, `center` или `right`, чтобы при изменении ширины сохранить соответствующую горизонтальную точку. Из логических значений true соответствует `left`, false — `none`. При `wordWrap` сохраняется ширина и меняется высота. Верх поля остаётся на месте.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `center`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.autoSize = "center";
field.text = "Fit the caption";
trace(field.autoSize);
```

[TextField](TextField.md) · [TextField._width](TextField._width.md) · [TextField._height](TextField._height.md) · [TextField.wordWrap](TextField.wordWrap.md) · [TextField.textWidth](TextField.textWidth.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_AUTOSIZE.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2372) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#autoSize)
