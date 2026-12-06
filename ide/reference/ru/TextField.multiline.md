# TextField.multiline

[English](../en/TextField.multiline.md)

Разрешает явным переводам строки создавать несколько видимых строк. По умолчанию у динамического поля false.

## Синтаксис

```actionscript
field.multiline:Boolean
```

## Результат и ошибки

Включите для абзацев или многострочного ввода. Для автоматического переноса по ширине добавьте `wordWrap`. При фиксированной высоте используйте вертикальную прокрутку.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field.text = "First\nSecond";
trace(field.multiline);
```

[TextField](TextField.md) · [TextField.wordWrap](TextField.wordWrap.md) · [TextField.scroll](TextField.scroll.md) · [TextField.textHeight](TextField.textHeight.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_LAYOUT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2340) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#multiline)
