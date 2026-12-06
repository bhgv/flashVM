# TextField.getScalarCount

[English](../en/TextField.getScalarCount.md)

Считает скаляры Unicode в обычном тексте поля. Дополнительный скаляр даёт единицу независимо от представления в UTF-16.

## Синтаксис

```actionscript
field.getScalarCount():Number
```

## Результат и ошибки

Возвращает неотрицательное целое число. Используйте его для скалярных API каретки и предпросмотра FlashVM. API с UTF-16 используют `length`.

## Доступность

Расширение AVM1 FlashVM · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Для одного текста вызовы выведут `3` скаляра и `4` единицы UTF-16.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(field.getScalarCount());
trace(field.length);
```

[TextField](TextField.md) · [TextField.length](TextField.length.md) · [TextField.getCaretX](TextField.getCaretX.md) · [TextField.setSelectionPreview](TextField.setSelectionPreview.md) · [String.scalarCount](String.scalarCount.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_preview_methods.inc#L8)
