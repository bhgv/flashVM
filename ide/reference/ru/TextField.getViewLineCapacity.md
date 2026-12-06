# TextField.getViewLineCapacity

[English](../en/TextField.getViewLineCapacity.md)

Вычисляет вместимость видимой области в полных визуальных строках при текущем стиле.

## Синтаксис

```actionscript
field.getViewLineCapacity():Number
```

## Результат и ошибки

Возвращает вместимость, минимум 1, даже для пустого поля или текста короче области. Учитывает измеренную высоту строки и внутреннюю геометрию поля. Для номера последней показанной строки используйте `bottomScroll`.

## Доступность

Расширение AVM1 FlashVM · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Запустите код в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `1`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._height = 8;
trace(field.getViewLineCapacity());
```

[TextField](TextField.md) · [TextField.bottomScroll](TextField.bottomScroll.md) · [TextField.textHeight](TextField.textHeight.md) · [TextField._height](TextField._height.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_SCROLL.ru.md) · [Реализация](../../../flashVM/src/standard/text_preview_methods.inc#L63)
