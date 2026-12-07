# Mouse

[English](../en/Mouse.md)

Подписывает на события основного указателя хоста и меняет видимость нативного курсора. Положение доступно через координаты MovieClip.

## Синтаксис

```actionscript
Mouse
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.595. FlashVM получает события основного указателя от хоста, в том числе от первого касания.

## Пример

```actionscript
var oldState = Mouse.hide();
trace(oldState);
Mouse.show();
```

## См. также

[Mouse.hide](Mouse.hide.md) · [Mouse.show](Mouse.show.md) · [Mouse.addListener](Mouse.addListener.md) · [MovieClip._xmouse](MovieClip._xmouse.md) · [MovieClip._ymouse](MovieClip._ymouse.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MOUSE.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Mouse.html)
