# TextField._visible

[English](../en/TextField._visible.md)

Управляет видимостью поля на сцене. По умолчанию true.

## Синтаксис

```actionscript
field._visible:Boolean
```

## Результат и ошибки

Скрытое поле сохраняет текст, формат и положение. Значение true снова показывает поле.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `false`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._visible = false;
trace(field._visible);
```

[TextField](TextField.md) · [TextField._alpha](TextField._alpha.md) · [TextField.text](TextField.text.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2979) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_visible)
