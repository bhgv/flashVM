# TextField._x

[English](../en/TextField._x.md)

Положение внешней рамки поля по горизонтали в локальных пикселях родителя.

## Синтаксис

```actionscript
field._x:Number
```

## Результат и ошибки

FlashVM принимает конечные позиции от −1000000 до 1000000. Запись перемещает поле. Прокрутка внутри поля независима.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · Текстовая библиотека в автономном и парном FlashVM.

## Пример

Создайте поле в ролике с зарегистрированным шрифтом по умолчанию. В Output появится `28`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._x = 28;
trace(field._x);
```

[TextField](TextField.md) · [TextField._y](TextField._y.md) · [TextField.autoSize](TextField.autoSize.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [Руководство по реализации](../../../flashVM/doc/TEXT_AUTOSIZE.ru.md) · [Реализация](../../../flashVM/src/standard/text.cpp#L2424) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_x)
