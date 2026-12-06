# TextField.variable

[English](../en/TextField.variable.md)

Связывает размещённое поле с переменной AVM1 в содержащем таймлайне или именованной цели. По умолчанию привязка пустая.

## Синтаксис

```actionscript
field.variable:String
```

## Результат и ошибки

Укажите имя переменной или поддерживаемый путь с указанием цели. FlashVM читает значение перед доступом к тексту и перед рисованием, а правки записывает в ту же переменную. Пустая строка снимает привязку.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Задайте связанную переменную, прочитайте поле и измените его. В Output появятся `Ready` и затем `Done`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
_root.captionValue = "Ready";
field.variable = "captionValue";
trace(field.text);
field.text = "Done";
trace(_root.captionValue);
```

[TextField](TextField.md) · [TextField.text](TextField.text.md) · [TextField.htmlText](TextField.htmlText.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text_binding.cpp#L116) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#variable)
