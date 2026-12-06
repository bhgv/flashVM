# TextField.html

[English](../en/TextField.html.md)

Выбирает, как обрабатывать `htmlText`. При true используется поддержанная разметка Flash HTML. При false значение остаётся буквальным текстом.

## Синтаксис

```actionscript
field.html:Boolean
```

## Результат и ошибки

У динамического поля по умолчанию false. Задайте флаг, затем присвойте `htmlText` для разбора нового значения. Свойство `text` по-прежнему даёт обычный текст.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `Ready`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.htmlText = "<u>Ready</u>";
trace(field.text);
```

[TextField](TextField.md) · [TextField.htmlText](TextField.htmlText.md) · [TextField.text](TextField.text.md) · [TextField.condenseWhite](TextField.condenseWhite.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2258) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#html)
