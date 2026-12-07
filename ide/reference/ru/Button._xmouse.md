# Button._xmouse

[English](../en/Button._xmouse.md)

Читает горизонтальную координату указателя в локальной системе кнопки, в пикселях.

## Синтаксис

```actionscript
_xmouse:Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет прототип кнопкам из SWF 6–8. SWF 8 добавляет фильтры и смешивание. Плеер в связке с DisVM использует тот же движок отображения.

## Пример

Разместите на корневой шкале созданную в редакторе кнопку с именем actionButton. Примеры используют этот экземпляр.

```actionscript
var button = _root.actionButton;
trace(button._xmouse);
```

## См. также

[Button](Button.md) · [Button._ymouse](Button._ymouse.md) · [Key](Key.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Button.html#_xmouse)
