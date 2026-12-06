# TextField.getCaretX

[English](../en/TextField.getCaretX.md)

Читает горизонтальную позицию вставки на визуальной строке после шейпинга.

## Синтаксис

```actionscript
field.getCaretX(index:Number):Number
```

## Параметры

- `index` — Целый индекс от 0 до `getScalarCount()` включительно в скалярах Unicode. Число скаляров соответствует концу поля.

## Результат и ошибки

Возвращает горизонтальную позицию в пикселях с учётом выравнивания до прокрутки и прибавления внешнего отступа. Недопустимый индекс или ошибка раскладки могут сорвать расчёт. Для каретки на сцене учтите положение поля, отступ и прокрутку.

## Доступность

Расширение AVM1 FlashVM · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Запросите позицию вставки после первых двух букв подписи с выравниванием слева. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(!!field.getCaretX(2));
```

[TextField](TextField.md) · [TextField.getScalarCount](TextField.getScalarCount.md) · [TextField.hscroll](TextField.hscroll.md) · [MovieClip.getTextScalarAtPoint](MovieClip.getTextScalarAtPoint.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL.ru.md) · [Реализация](../../../flashVM/src/standard/text_display.inc#L122)
