# TextField.wordWrap

[English](../en/TextField.wordWrap.md)

Переносит длинный текст по доступной внутренней ширине поля. По умолчанию false.

## Синтаксис

```actionscript
field.wordWrap:Boolean
```

## Результат и ошибки

Укажите true у многострочного поля. Изменение ширины переразмещает текст и может менять диапазон прокрутки. При `autoSize` перенос сохраняет ширину и подгоняет высоту.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field.wordWrap = true;
field._width = 36;
field.text = "Wrap a long label";
trace(field.wordWrap);
```

[TextField](TextField.md) · [TextField.multiline](TextField.multiline.md) · [TextField.autoSize](TextField.autoSize.md) · [TextField.maxscroll](TextField.maxscroll.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_LAYOUT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2340) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#wordWrap)
