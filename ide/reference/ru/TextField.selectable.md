# TextField.selectable

[English](../en/TextField.selectable.md)

Управляет выделением текста указателем. По умолчанию true.

## Синтаксис

```actionscript
field.selectable:Boolean
```

## Результат и ошибки

Укажите false для подписи без выделения указателем. Режим редактирования задаётся через `type`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `false`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.selectable = false;
trace(field.selectable);
```

[TextField](TextField.md) · [TextField.type](TextField.type.md) · [TextField.replaceSel](TextField.replaceSel.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2978) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#selectable)
