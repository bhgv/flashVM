# TextField.text

[English](../en/TextField.text.md)

Читает или заменяет обычный текст Unicode в поле. Текст размещается с текущим форматом и в пределах видимой области.

## Синтаксис

```actionscript
field.text:String
```

## Результат и ошибки

FlashVM принимает до 4096 скаляров Unicode и 16384 байтов UTF-8. Запись обновляет раскладку и связанную переменную. Программные изменения могут вызвать уведомление прокрутки, но не событие `onChanged`. Поддерживаемая разметка задаётся через `htmlText`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `Ready`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(field.text);
```

[TextField](TextField.md) · [TextField.htmlText](TextField.htmlText.md) · [TextField.length](TextField.length.md) · [TextField.replaceText](TextField.replaceText.md) · [TextField.variable](TextField.variable.md) · [TextField.onChanged](TextField.onChanged.md) · [Руководство по реализации](../../../flashVM/doc/STANDARD_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2248) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#text)
