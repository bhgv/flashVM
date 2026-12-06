# TextField._alpha

[English](../en/TextField._alpha.md)

Непрозрачность глифов и оформления поля в процентах. У нового поля значение равно 100.

## Синтаксис

```actionscript
field._alpha:Number
```

## Результат и ошибки

Задайте 0 для прозрачности, 100 — для полной непрозрачности. Сцена учитывает цвет и непрозрачность родительских объектов.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `50`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._alpha = 50;
trace(field._alpha);
```

[TextField](TextField.md) · [TextField._visible](TextField._visible.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2980) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_alpha)
