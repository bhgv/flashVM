# TextField.background

[English](../en/TextField.background.md)

Показывает сплошной фон под текстом. У нового поля флаг равен false.

## Синтаксис

```actionscript
field.background:Boolean
```

## Результат и ошибки

Задайте true, чтобы показать фон. Цвет RGB задаётся через `backgroundColor`.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
field.background = true;
trace(field.background);
```

[TextField](TextField.md) · [TextField.backgroundColor](TextField.backgroundColor.md) · [TextField._visible](TextField._visible.md) · [Руководство по реализации](../../../flashVM/doc/SWF_AUTHORED_TEXT.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2972) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#background)
