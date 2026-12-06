# TextField.embedFonts

[English](../en/TextField.embedFonts.md)

Переключает подходящие встроенные контуры SWF и зарегистрированный системный шрифт. В режиме встроенных шрифтов семейство и начертание ищутся в доступном каталоге.

## Синтаксис

```actionscript
field.embedFonts:Boolean
```

## Результат и ошибки

Укажите true для встроенного шрифта, false — для зарегистрированного шрифта. FlashVM подготавливает шрифт и раскладку перед переключением. При отсутствии шрифта возможна ошибка. Свойство отражает текущий режим поля.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `false`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
trace(field.embedFonts);
```

[TextField](TextField.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L1877) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#embedFonts)
